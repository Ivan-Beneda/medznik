#pragma once
#include "FieldPages.h"
#if defined(PLATFORM_WINDOWS)
#include "Windows/AllowWindowsPlatformTypes.h"
#else
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace basin::book
{
class Handle
{
    HANDLE value=INVALID_HANDLE_VALUE;
public:
    Handle()=default;
    Handle(const Handle&)=delete;
    Handle& operator=(const Handle&)=delete;
    ~Handle() { close(); }
    void use(HANDLE file) { value=file; }
    HANDLE get() const { return value; }
    bool valid() const { return value!=INVALID_HANDLE_VALUE && value!=nullptr; }
    bool close()
    {
        if (!valid()) return true;
        const auto old=value;
        value=INVALID_HANDLE_VALUE;
        return ::CloseHandle(old)!=0;
    }
};

// One lease per local Windows session and canonical fieldbook folder. It
// neither creates a lock file nor retains a mutex after the process closes.
// This is coordination between games, not a security or authentication key.
class Lease
{
    Handle folder,token;
    Names pages;
public:
    const Names& names() const { return pages; }
    Issue acquire(const std::wstring& directory)
    {
        if (folder.valid() || token.valid()) return Issue::InUse;
        folder.use(::CreateFileW(directory.c_str(),FILE_READ_ATTRIBUTES,FILE_SHARE_READ|FILE_SHARE_WRITE,
            nullptr,OPEN_EXISTING,FILE_FLAG_BACKUP_SEMANTICS|FILE_FLAG_OPEN_REPARSE_POINT,nullptr));
        BY_HANDLE_FILE_INFORMATION info{};
        if (!folder.valid() || !::GetFileInformationByHandle(folder.get(),&info)) return Issue::Storage;
        if (!(info.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY) ||
            (info.dwFileAttributes&FILE_ATTRIBUTE_REPARSE_POINT)) return Issue::Unknown;
        const auto n=::GetFinalPathNameByHandleW(folder.get(),nullptr,0,FILE_NAME_NORMALIZED);
        if (!n || n>32768) return Issue::Storage;
        std::wstring path(n,L' ');
        const auto used=::GetFinalPathNameByHandleW(folder.get(),path.data(),n,FILE_NAME_NORMALIZED);
        if (!used || used>=n) return Issue::Storage;
        path.resize(used);
        pages={path+L"\\North.sav",path+L"\\South.sav"};
        if (::CharUpperBuffW(path.data(),used)!=used) return Issue::Storage;
        std::uint64_t id=14695981039346656037ULL;
        for (const auto c:path) id=(id^std::uint64_t(c))*1099511628211ULL;
        const auto label=L"Local\\Medznik.Fieldbook."+std::to_wstring(id);
        ::SetLastError(ERROR_SUCCESS);
        const auto item=::CreateMutexW(nullptr,FALSE,label.c_str());
        const auto result=::GetLastError();
        token.use(item);
        if (!token.valid()) return Issue::Storage;
        if (result==ERROR_ALREADY_EXISTS)
        {
            token.close();
            return Issue::InUse;
        }
        return Issue::Clear;
    }
};

// Native Windows handles let us compare a target and write to that same
// open file without first truncating it. No FILE_SHARE_WRITE or SHARE_DELETE
// for either page while committing. A missing target must still be missing
// at CREATE_NEW. A valid survivor never becomes a write destination.
class Leaf
{
    Handle file;
public:
    bool close() { return file.close(); }
    Issue read(PageBytes& out) const
    {
        out=PageBytes{};
        if (!file.valid()) return Issue::Clear;
        BY_HANDLE_FILE_INFORMATION info{};
        if (!::GetFileInformationByHandle(file.get(),&info)) return Issue::Storage;
        if (info.dwFileAttributes&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT) ||
            info.nNumberOfLinks!=1 || info.nFileSizeHigh || info.nFileSizeLow>PageBytes::Length)
            return Issue::Unknown;
        if (!::SetFilePointerEx(file.get(),{},nullptr,FILE_BEGIN)) return Issue::Storage;
        DWORD bytes=0;
        if (info.nFileSizeLow && (!::ReadFile(file.get(),out.bytes.data(),info.nFileSizeLow,&bytes,nullptr) ||
                                  bytes!=info.nFileSizeLow)) return Issue::Storage;
        out.size=int(bytes);
        return Issue::Clear;
    }
    Issue view(const std::wstring& name,PageBytes& out)
    {
        file.use(::CreateFileW(name.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,
            FILE_FLAG_OPEN_REPARSE_POINT,nullptr));
        if (!file.valid() && ::GetLastError()!=ERROR_FILE_NOT_FOUND) return Issue::Storage;
        return read(out);
    }
    Issue edit(const std::wstring& name,const PageBytes& expected)
    {
        file.use(::CreateFileW(name.c_str(),GENERIC_READ|GENERIC_WRITE,FILE_SHARE_READ,nullptr,
            expected.absent()?CREATE_NEW:OPEN_EXISTING,FILE_FLAG_OPEN_REPARSE_POINT,nullptr));
        if (!file.valid())
        {
            const auto code=::GetLastError();
            return code==ERROR_FILE_EXISTS || code==ERROR_ALREADY_EXISTS || code==ERROR_FILE_NOT_FOUND
                ? Issue::Changed : Issue::Storage;
        }
        PageBytes actual;
        const auto status=read(actual);
        if (status!=Issue::Clear) return status;
        return (expected.absent()?actual.size==0:actual==expected)?Issue::Clear:Issue::Changed;
    }
    bool replace(const PageBytes& payload)
    {
        if (!::SetFilePointerEx(file.get(),{},nullptr,FILE_BEGIN)) return false;
        DWORD sent=0;
        return ::WriteFile(file.get(),payload.bytes.data(),PageBytes::Length,&sent,nullptr) &&
            sent==PageBytes::Length && ::SetEndOfFile(file.get());
    }
    bool Flush(bool full)
    {
        // Same Windows durability operation as UE's IFileHandle::Flush(true).
        return full && ::FlushFileBuffers(file.get())!=0;
    }
};

inline Issue inspect(const Names& names,Pair& out)
{
    Leaf holds[2];
    for (std::size_t i=0;i<2;++i)
    {
        const auto state=holds[i].view(names[i],out[i]);
        if (state!=Issue::Clear) return state;
    }
    return Issue::Clear;
}

enum class Phase { Open, Write, Flush, Close, Verify };
struct Normal
{
    bool operator()(Phase) const { return true; }
};

template<class Audit=Normal>
Answer commit(const Ticket& job,const Audit& checkStep={})
{
    if (!job.next || job.next>1000000000000ULL || job.payload.edition()!=job.next)
        return {Issue::Invalid};
    const auto target=std::size_t(job.next&1),other=1-target;
    if (job.next==1?!job.expected[other].absent():job.expected[other].edition()!=job.next-1)
        return {Issue::Invalid};
    if (!job.repair && job.expected[target].edition()>=job.next) return {Issue::Invalid};
    Leaf survivor;
    PageBytes prior;
    auto status=survivor.view(job.names[other],prior);
    if (status!=Issue::Clear) return {status};
    if (prior!=job.expected[other] || (job.next>1 && prior.absent())) return {Issue::Changed};
    if (!checkStep(Phase::Open)) return {Issue::Storage};
    Leaf page;
    status=page.edit(job.names[target],job.expected[target]);
    if (status!=Issue::Clear) return {status};
    auto trouble=[&]()
    {
        Answer answer{Issue::Storage};
        answer.observed=page.read(answer.own)==Issue::Clear;
        return answer;
    };
    if (!checkStep(Phase::Write) || !page.replace(job.payload) ||
        !checkStep(Phase::Flush) || !page.Flush(true)) return trouble();
    // A close/read-back error never confirms the write. A subsequent retry
    // must find precisely this payload, rewrite and flush it again.
    const Answer afterWrite{Issue::Storage,job.payload,true};
    if (!page.close() || !checkStep(Phase::Close) || !checkStep(Phase::Verify)) return afterWrite;
    Leaf reopened,otherAgain;
    PageBytes actual,still;
    status=reopened.view(job.names[target],actual);
    if (status!=Issue::Clear) return afterWrite;
    if (actual!=job.payload) return {Issue::Changed};
    status=prior.absent()?otherAgain.view(job.names[other],still):survivor.read(still);
    if (status!=Issue::Clear) return afterWrite;
    if (still!=prior) return {Issue::Changed};
    return {};
}
}
#if defined(PLATFORM_WINDOWS)
#include "Windows/HideWindowsPlatformTypes.h"
#endif

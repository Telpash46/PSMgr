#define WIN32_LEAN_AND_MEAN
#define INITGUID
#include <windows.h>

#include <roapi.h>
#include <winstring.h>

#include <asyncinfo.h>
#include <windows.foundation.h>
#include <windows.foundation.collections.h>
#include <windows.security.credentials.h>
#include <windows.security.cryptography.h>

#include "WinHello.h"

#include <cwchar>
#include <string>

namespace WinHello {
namespace {

namespace WF = ABI::Windows::Foundation;
namespace WC = ABI::Windows::Security::Credentials;
namespace WS = ABI::Windows::Storage::Streams;
namespace WCrypt = ABI::Windows::Security::Cryptography;

template <class T>
class ComPtr
{
public:
    ComPtr() = default;
    explicit ComPtr(T *pointer, bool addRef = false)
        : m_pointer(pointer)
    {
        if (m_pointer && addRef) {
            m_pointer->AddRef();
        }
    }
    ~ComPtr()
    {
        if (m_pointer) {
            m_pointer->Release();
        }
    }

    ComPtr(const ComPtr &other)
        : m_pointer(other.m_pointer)
    {
        if (m_pointer) {
            m_pointer->AddRef();
        }
    }
    ComPtr &operator=(const ComPtr &other)
    {
        if (this == &other) {
            return *this;
        }
        if (m_pointer) {
            m_pointer->Release();
        }
        m_pointer = other.m_pointer;
        if (m_pointer) {
            m_pointer->AddRef();
        }
        return *this;
    }

    T *get() const { return m_pointer; }
    T **out() { return &m_pointer; }
    T *operator->() const { return m_pointer; }
    explicit operator bool() const { return m_pointer != nullptr; }

private:
    T *m_pointer = nullptr;
};

class ComInit
{
public:
    ComInit()
    {
        const HRESULT hr = RoInitialize(RO_INIT_MULTITHREADED);
        m_owns = SUCCEEDED(hr) && hr != S_FALSE;
    }
    ~ComInit()
    {
        if (m_owns) {
            RoUninitialize();
        }
    }

private:
    bool m_owns = false;
};

class HString
{
public:
    explicit HString(const QString &value)
    {
        const std::wstring wide = value.toStdWString();
        WindowsCreateString(wide.c_str(), static_cast<UINT32>(wide.size()), &m_value);
    }
    ~HString()
    {
        if (m_value) {
            WindowsDeleteString(m_value);
        }
    }
    HSTRING get() const { return m_value; }
    bool isValid() const { return m_value != nullptr; }

private:
    HSTRING m_value = nullptr;
};

template <class T>
struct HandlerIid;

template <>
struct HandlerIid<bool> {
    static const IID &value()
    {
        return IID___FIAsyncOperationCompletedHandler_1_boolean;
    }
};

template <>
struct HandlerIid<WC::KeyCredentialRetrievalResult *> {
    static const IID &value()
    {
        return IID___FIAsyncOperationCompletedHandler_1_Windows__CSecurity__CCredentials__CKeyCredentialRetrievalResult;
    }
};

template <>
struct HandlerIid<WC::KeyCredentialOperationResult *> {
    static const IID &value()
    {
        return IID___FIAsyncOperationCompletedHandler_1_Windows__CSecurity__CCredentials__CKeyCredentialOperationResult;
    }
};

template <class T>
class WaitHandler : public WF::IAsyncOperationCompletedHandler<T>
{
public:
    explicit WaitHandler(HANDLE event)
        : m_ref(1), m_event(event), m_status(Started)
    {
    }

    ~WaitHandler()
    {
        if (m_event) {
            CloseHandle(m_event);
        }
    }

    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void **ppv) override
    {
        if (!ppv) {
            return E_POINTER;
        }
        // put_Completed asks for the concrete handler IID (or IUnknown).
        // Returning E_NOINTERFACE here is what made Windows Hello hang on
        // "Working...": the completion callback was never registered.
        if (riid == IID_IUnknown || riid == HandlerIid<T>::value()) {
            *ppv = static_cast<WF::IAsyncOperationCompletedHandler<T> *>(this);
            AddRef();
            return S_OK;
        }
        *ppv = nullptr;
        return E_NOINTERFACE;
    }

    ULONG STDMETHODCALLTYPE AddRef() override
    {
        return InterlockedIncrement(&m_ref);
    }

    ULONG STDMETHODCALLTYPE Release() override
    {
        const ULONG result = InterlockedDecrement(&m_ref);
        if (result == 0) {
            delete this;
        }
        return result;
    }

    HRESULT STDMETHODCALLTYPE Invoke(WF::IAsyncOperation<T> *operation,
                                    ::AsyncStatus status) override
    {
        (void)operation;
        m_status = status;
        SetEvent(m_event);
        return S_OK;
    }

    ::AsyncStatus status() const { return m_status; }

private:
    volatile LONG m_ref;
    HANDLE m_event;
    ::AsyncStatus m_status;
};

template <class T, class R>
bool waitAsync(WF::IAsyncOperation<T> *operation, R *result)
{
    if (!operation) {
        return false;
    }

    HANDLE event = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    if (!event) {
        return false;
    }

    auto *handler = new WaitHandler<T>(event);
    const HRESULT completedHr = operation->put_Completed(handler);
    if (FAILED(completedHr)) {
        handler->Release(); // also closes the event
        return false;
    }

    // The callback normally wakes us. Polling IAsyncInfo::get_Status() as well
    // makes the wait robust when a WinRT apartment delivers it elsewhere.
    IAsyncInfo *rawInfo = nullptr;
    if (FAILED(operation->QueryInterface(IID_IAsyncInfo,
                                         reinterpret_cast<void **>(&rawInfo)))) {
        rawInfo = nullptr;
    }
    ComPtr<IAsyncInfo> info(rawInfo);

    constexpr DWORD kTimeoutMs = 60000;
    const DWORD start = GetTickCount();
    ::AsyncStatus status = Started;
    bool finished = false;
    while (!finished) {
        const DWORD waitResult = WaitForSingleObject(event, 100);
        if (info && FAILED(info->get_Status(&status))) {
            status = Started;
        }
        if (waitResult == WAIT_OBJECT_0 || status != Started) {
            finished = true;
            break;
        }
        if (GetTickCount() - start >= kTimeoutMs) {
            // Let Windows Hello finish its own cleanup on callback.
            if (info) {
                info->Cancel();
            }
            handler->Release();
            return false;
        }
    }

    const bool completed = status == Completed
                           && (handler->status() == Completed
                               || handler->status() == Started);
    HRESULT resultHr = S_OK;
    if (completed && result) {
        resultHr = operation->GetResults(result);
    }
    handler->Release();
    return completed && SUCCEEDED(resultHr);
}

template <class T>
ComPtr<T> activationFactory(const wchar_t *classId, REFIID iid)
{
    HSTRING stringId = nullptr;
    if (FAILED(WindowsCreateString(classId,
                                   static_cast<UINT32>(wcslen(classId)),
                                   &stringId))) {
        return ComPtr<T>();
    }
    void *factory = nullptr;
    const HRESULT hr = RoGetActivationFactory(stringId, iid, &factory);
    WindowsDeleteString(stringId);
    if (FAILED(hr)) {
        return ComPtr<T>();
    }
    return ComPtr<T>(static_cast<T *>(factory));
}

ComPtr<WC::IKeyCredentialManagerStatics> manager()
{
    return activationFactory<WC::IKeyCredentialManagerStatics>(
        L"Windows.Security.Credentials.KeyCredentialManager",
        IID___x_ABI_CWindows_CSecurity_CCredentials_CIKeyCredentialManagerStatics);
}

ComPtr<WCrypt::ICryptographicBufferStatics> cryptoBuffer()
{
    return activationFactory<WCrypt::ICryptographicBufferStatics>(
        L"Windows.Security.Cryptography.CryptographicBuffer",
        IID___x_ABI_CWindows_CSecurity_CCryptography_CICryptographicBufferStatics);
}

ComPtr<WS::IBuffer> makeBuffer(const QByteArray &data)
{
    const auto statics = cryptoBuffer();
    if (!statics) {
        return ComPtr<WS::IBuffer>();
    }
    WS::IBuffer *buffer = nullptr;
    const HRESULT hr = statics->CreateFromByteArray(
        static_cast<UINT32>(data.size()),
        reinterpret_cast<BYTE *>(const_cast<char *>(data.constData())),
        &buffer);
    if (FAILED(hr)) {
        return ComPtr<WS::IBuffer>();
    }
    return ComPtr<WS::IBuffer>(buffer);
}

bool copyBuffer(WS::IBuffer *buffer, QByteArray *out)
{
    if (!buffer || !out) {
        return false;
    }
    const auto statics = cryptoBuffer();
    if (!statics) {
        return false;
    }
    UINT32 size = 0;
    BYTE *bytes = nullptr;
    if (FAILED(statics->CopyToByteArray(buffer, &size, &bytes))) {
        return false;
    }
    *out = QByteArray(reinterpret_cast<const char *>(bytes),
                      static_cast<qsizetype>(size));
    CoTaskMemFree(bytes);
    return true;
}

ComPtr<WC::IKeyCredential> retrieveCredential(const QString &name,
                                              bool createIfMissing,
                                              QString *error)
{
    const auto keyManager = manager();
    if (!keyManager) {
        if (error) {
            *error = QStringLiteral("KeyCredentialManager is unavailable");
        }
        return ComPtr<WC::IKeyCredential>();
    }

    HString hName(name);
    if (!hName.isValid()) {
        if (error) {
            *error = QStringLiteral("Cannot allocate credential name");
        }
        return ComPtr<WC::IKeyCredential>();
    }

    WF::IAsyncOperation<WC::KeyCredentialRetrievalResult *> *operation = nullptr;
    const HRESULT hr = createIfMissing
                           ? keyManager->RequestCreateAsync(
                                 hName.get(),
                                 WC::KeyCredentialCreationOption_ReplaceExisting,
                                 &operation)
                           : keyManager->OpenAsync(hName.get(), &operation);
    if (FAILED(hr)) {
        if (error) {
            *error = QStringLiteral("Cannot open Windows Hello credential");
        }
        return ComPtr<WC::IKeyCredential>();
    }

    WC::IKeyCredentialRetrievalResult *result = nullptr;
    if (!waitAsync(operation, &result)) {
        operation->Release();
        if (error) {
            *error = QStringLiteral("Windows Hello credential request timed out");
        }
        return ComPtr<WC::IKeyCredential>();
    }
    operation->Release();

    ComPtr<WC::IKeyCredentialRetrievalResult> resultPtr(result);
    WC::KeyCredentialStatus status = WC::KeyCredentialStatus_UnknownError;
    resultPtr->get_Status(&status);
    if (status != WC::KeyCredentialStatus_Success) {
        if (error) {
            *error = status == WC::KeyCredentialStatus_UserCanceled
                         ? QStringLiteral("Windows Hello request was cancelled")
                         : QStringLiteral("Windows Hello credential is unavailable");
        }
        return ComPtr<WC::IKeyCredential>();
    }

    WC::IKeyCredential *credential = nullptr;
    if (FAILED(resultPtr->get_Credential(&credential)) || !credential) {
        if (error) {
            *error = QStringLiteral("Windows Hello did not return a credential");
        }
        return ComPtr<WC::IKeyCredential>();
    }
    return ComPtr<WC::IKeyCredential>(credential);
}

} // namespace

bool available()
{
#ifdef Q_OS_WIN
    return true;
#else
    return false;
#endif
}

bool isSupported(QString *error)
{
#ifdef Q_OS_WIN
    ComInit com;
    const auto keyManager = manager();
    if (!keyManager) {
        if (error) {
            *error = QStringLiteral("KeyCredentialManager is unavailable");
        }
        return false;
    }

    WF::IAsyncOperation<bool> *operation = nullptr;
    if (FAILED(keyManager->IsSupportedAsync(&operation))) {
        if (error) {
            *error = QStringLiteral("Cannot query Windows Hello support");
        }
        return false;
    }

    boolean supported = false;
    const bool ok = waitAsync(operation, &supported);
    operation->Release();
    if (!ok) {
        if (error) {
            *error = QStringLiteral("Windows Hello support check timed out");
        }
        return false;
    }
    return supported != 0;
#else
    if (error) {
        *error = QStringLiteral("Windows Hello is only available on Windows");
    }
    return false;
#endif
}

bool createCredential(const QString &name, QString *error)
{
#ifdef Q_OS_WIN
    ComInit com;
    return static_cast<bool>(retrieveCredential(name, true, error));
#else
    Q_UNUSED(name);
    if (error) {
        *error = QStringLiteral("Windows Hello is only available on Windows");
    }
    return false;
#endif
}

bool sign(const QString &name, const QByteArray &data,
          QByteArray *signature, QString *error)
{
#ifdef Q_OS_WIN
    ComInit com;
    const auto credential = retrieveCredential(name, false, error);
    if (!credential) {
        return false;
    }
    const auto input = makeBuffer(data);
    if (!input) {
        if (error) {
            *error = QStringLiteral("Cannot prepare Windows Hello challenge");
        }
        return false;
    }

    WF::IAsyncOperation<WC::KeyCredentialOperationResult *> *operation = nullptr;
    if (FAILED(credential->RequestSignAsync(input.get(), &operation))) {
        if (error) {
            *error = QStringLiteral("Cannot request Windows Hello signature");
        }
        return false;
    }

    WC::IKeyCredentialOperationResult *result = nullptr;
    if (!waitAsync(operation, &result)) {
        operation->Release();
        if (error) {
            *error = QStringLiteral("Windows Hello signature request timed out");
        }
        return false;
    }
    operation->Release();

    ComPtr<WC::IKeyCredentialOperationResult> resultPtr(result);
    WC::KeyCredentialStatus status = WC::KeyCredentialStatus_UnknownError;
    resultPtr->get_Status(&status);
    if (status != WC::KeyCredentialStatus_Success) {
        if (error) {
            *error = status == WC::KeyCredentialStatus_UserCanceled
                         ? QStringLiteral("Windows Hello request was cancelled")
                         : QStringLiteral("Windows Hello could not sign the challenge");
        }
        return false;
    }

    WS::IBuffer *signatureBuffer = nullptr;
    if (FAILED(resultPtr->get_Result(&signatureBuffer))) {
        if (error) {
            *error = QStringLiteral("Windows Hello returned no signature");
        }
        return false;
    }
    ComPtr<WS::IBuffer> signaturePtr(signatureBuffer);
    return copyBuffer(signaturePtr.get(), signature);
#else
    Q_UNUSED(name);
    Q_UNUSED(data);
    Q_UNUSED(signature);
    if (error) {
        *error = QStringLiteral("Windows Hello is only available on Windows");
    }
    return false;
#endif
}

} // namespace WinHello

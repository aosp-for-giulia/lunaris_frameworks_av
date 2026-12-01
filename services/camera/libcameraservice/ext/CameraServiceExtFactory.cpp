#include "CameraServiceExtFactory.h"

#include <dlfcn.h>
#include <log/log.h>
#include <utils/Errors.h>

namespace android {
namespace {

using GetFactory = void* (*)();
using GetCameraServiceExt = void* (*)(void*);
using OnTransact = int (*)(void*, uint32_t, const Parcel&, Parcel*, uint32_t);

struct CameraServiceExtension {
    void* factory;
    GetCameraServiceExt getCameraServiceExt;
    OnTransact onTransact;
};

CameraServiceExtension loadCameraServiceExtension() {
    void* handle = dlopen("system_ext/lib64/libcsextimpl.so", RTLD_NOW);
    if (handle == nullptr) {
        ALOGE("CameraServiceExtFactory: dlopen failed: %s", dlerror());
        return {};
    }

    auto getFactory = reinterpret_cast<GetFactory>(dlsym(handle, "getExtFactoryImpl"));
    auto getCameraServiceExt = reinterpret_cast<GetCameraServiceExt>(
            dlsym(handle, "_ZN7android10ExtFactory19getCameraServiceExtEv"));
    auto onTransact = reinterpret_cast<OnTransact>(dlsym(
            handle, "_ZN7android20CameraServiceExtImpl10onTransactEjRKNS_6ParcelEPS1_j"));
    if (getFactory == nullptr || getCameraServiceExt == nullptr || onTransact == nullptr) {
        ALOGE("CameraServiceExtFactory: required entry point missing from libcsextimpl.so");
        dlclose(handle);
        return {};
    }

    void* factory = getFactory();
    if (factory == nullptr) {
        ALOGE("CameraServiceExtFactory: getExtFactoryImpl returned null");
        dlclose(handle);
        return {};
    }

    // Keep the library loaded for the lifetime of the factory and extension objects.
    return {factory, getCameraServiceExt, onTransact};
}

const CameraServiceExtension& getCameraServiceExtension() {
    static const CameraServiceExtension extension = loadCameraServiceExtension();
    return extension;
}

} // namespace

void* CameraServiceExtFactory::getInstance() {
    // The vendor library calls virtual methods on this object from its Binder handler.
    return getCameraServiceExtension().factory;
}

int CameraServiceExtFactory::onTransact(uint32_t code, const Parcel& data, Parcel* reply,
        uint32_t flags) {
    const auto& extension = getCameraServiceExtension();
    if (extension.factory == nullptr) {
        return UNKNOWN_TRANSACTION;
    }

    static void* const service = extension.getCameraServiceExt(extension.factory);
    if (service == nullptr) {
        return UNKNOWN_TRANSACTION;
    }
    return extension.onTransact(service, code, data, reply, flags);
}

CameraServiceExtFactory::~CameraServiceExtFactory() = default;

} // namespace android

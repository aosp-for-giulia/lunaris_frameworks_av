#pragma once

#include <binder/Parcel.h>

namespace android {

class CameraServiceExtFactory {
public:
    static void* getInstance();
    static int onTransact(uint32_t code, const Parcel& data, Parcel* reply, uint32_t flags);
    virtual ~CameraServiceExtFactory();
};

} // namespace android

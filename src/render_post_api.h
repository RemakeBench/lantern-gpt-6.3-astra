#pragma once
#include "render_post.h"
#include <cuda_runtime_api.h>
namespace lantern::rt {
void launchReflections(const Params&,V* env,cudaStream_t stream);
void launchSky(const Params&,cudaStream_t stream);
void launchSuppressOutliers(const Params&,cudaStream_t stream);
void launchFinish(const Params&,const V* filtered,const Lens&,const Halo&,V* temp,
                  unsigned char* rgb,cudaStream_t stream);
}

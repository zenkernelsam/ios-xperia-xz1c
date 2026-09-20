// _nghttp2_time_now_sec @ 0x10045ffdc
__darwin_time_t nghttp2_time_now_sec()
{
  __darwin_time_t result; // x0
  timespec v1; // [xsp+0h] [xbp-10h] BYREF

  if ( clock_gettime(_CLOCK_MONOTONIC, &v1) != -1 )
    return v1.tv_sec;
  result = time(0);
  if ( result == -1 )
    return 0;
  return result;
}

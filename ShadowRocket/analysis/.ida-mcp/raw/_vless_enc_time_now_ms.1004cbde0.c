// _vless_enc_time_now_ms @ 0x1004cbde0
__darwin_time_t vless_enc_time_now_ms()
{
  timeval v1; // [xsp+0h] [xbp-10h] BYREF

  if ( gettimeofday(&v1, 0) )
    return 1000 * time(0);
  else
    return 1000 * v1.tv_sec + v1.tv_usec / 1000;
}

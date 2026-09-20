// _wireguard_sys_now_ns @ 0x1003a2918
uint64_t wireguard_sys_now_ns()
{
  if ( !dword_100802EFC )
    mach_timebase_info((mach_timebase_info_t)&dword_100802EF8);
  return mach_continuous_time() * (unsigned int)dword_100802EF8 / (unsigned int)dword_100802EFC;
}

// _sys_now @ 0x10043f6b0
uint64_t sys_now()
{
  if ( !dword_100804534 )
    mach_timebase_info((mach_timebase_info_t)&dword_100804530);
  return mach_continuous_time() * (unsigned int)dword_100804530 / (unsigned int)dword_100804534 / 0xF4240;
}

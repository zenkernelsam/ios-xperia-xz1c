// _ngtcp2_system_timestamp @ 0x10049867c
uint64_t ngtcp2_system_timestamp()
{
  if ( !dword_1008048AC )
    mach_timebase_info((mach_timebase_info_t)&dword_1008048A8);
  return mach_continuous_time() * (unsigned int)dword_1008048A8 / (unsigned int)dword_1008048AC;
}

// _sodium_crit_enter @ 0x100412b48
__int64 __fastcall sodium_crit_enter(
        __int64 a1,
        __int64 a2,
        __int64 a3,
        __int64 a4,
        __int64 a5,
        __int64 a6,
        __int64 a7,
        __int64 a8,
        timespec a9)
{
  unsigned int v9; // w9
  unsigned int v10; // w8
  timespec v12; // [xsp+0h] [xbp-20h] BYREF

  v12.tv_sec = 0;
  v12.tv_nsec = 0;
  do
    v9 = __ldaxr(dword_1008044C4);
  while ( __stlxr(1u, dword_1008044C4) );
  if ( v9 )
  {
    do
    {
      nanosleep(&v12, 0);
      do
        v10 = __ldaxr(dword_1008044C4);
      while ( __stlxr(1u, dword_1008044C4) );
    }
    while ( v10 );
  }
  return 0;
}

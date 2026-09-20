// _ssh_random @ 0x1003fe028
__int64 __fastcall ssh_random(
        __int64 a1,
        unsigned __int64 a2,
        __int64 a3,
        __int64 a4,
        __int64 a5,
        __int64 a6,
        __int64 a7,
        __int64 a8,
        __int64 a9)
{
  if ( a2 >> 31 )
    return 0xFFFFFFFFLL;
  if ( (unsigned int)sub_1002E7330(a1, a2) == 1 )
    return 0;
  return 0xFFFFFFFFLL;
}

// _masque_h2_tick @ 0x1004484c8
__int64 __fastcall masque_h2_tick(__int64 a1, __int64 a2)
{
  if ( !a1 )
    return 4294967294LL;
  *(_QWORD *)(a1 + 480) = a2;
  return sub_100448048(a1);
}

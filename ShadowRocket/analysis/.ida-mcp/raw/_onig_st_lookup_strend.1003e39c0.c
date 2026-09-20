// _onig_st_lookup_strend @ 0x1003e39c0
__int64 __fastcall onig_st_lookup_strend(__int64 a1, __int64 a2, __int64 a3, __int64 a4)
{
  _QWORD v5[2]; // [xsp+0h] [xbp-10h] BYREF

  v5[0] = a2;
  v5[1] = a3;
  return onig_st_lookup(a1, v5, a4);
}

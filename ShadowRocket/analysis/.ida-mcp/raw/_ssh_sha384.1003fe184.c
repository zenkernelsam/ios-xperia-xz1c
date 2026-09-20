// _ssh_sha384 @ 0x1003fe184
__int64 __fastcall ssh_sha384(__int64 a1, __int64 a2, __int64 a3)
{
  __int64 v6; // x0
  __int64 v7; // x19
  __int64 v8; // x0
  __int64 v9; // x20

  v6 = sub_100267FF8();
  if ( !v6 )
    return 0xFFFFFFFFLL;
  v7 = v6;
  v8 = sub_1002687E8();
  if ( (unsigned int)sub_1002683F8(v7, v8, 0) && (unsigned int)sub_100268528(v7, a1, a2) )
  {
    if ( (unsigned int)sub_10026856C(v7, a3, 0) )
      v9 = 0;
    else
      v9 = 0xFFFFFFFFLL;
  }
  else
  {
    v9 = 0xFFFFFFFFLL;
  }
  sub_100268100(v7);
  return v9;
}

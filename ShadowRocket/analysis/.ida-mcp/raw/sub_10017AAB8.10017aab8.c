// sub_10017AAB8 @ 0x10017aab8
_QWORD *__fastcall sub_10017AAB8(__int64 a1, __int64 a2)
{
  __int64 v3; // x21
  __int64 v4; // x0
  __int64 v5; // x19
  _QWORD *v6; // x20

  v3 = ((__int64 (*)(void))new_obfs_class)();
  v4 = new_obfs_class(a2);
  if ( !(v3 | v4) )
    return 0;
  v5 = v4;
  v6 = calloc(1u, 0x20u);
  v6[3] = v3;
  if ( v3 )
    v6[1] = (*(__int64 (**)(void))(v3 + 8))();
  v6[2] = v5;
  if ( v5 )
    *v6 = (*(__int64 (**)(void))(v5 + 8))();
  return v6;
}

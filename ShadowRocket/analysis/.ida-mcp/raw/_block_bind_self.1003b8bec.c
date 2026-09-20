// _block_bind_self @ 0x1003b8bec
__int64 __fastcall block_bind_self(__int64 *a1, __int64 a2, int a3)
{
  _QWORD *v4; // x20
  __int64 v5; // x22
  __int64 v6; // x21
  _QWORD *v7; // x23
  _QWORD *v9; // [xsp+0h] [xbp-40h] BYREF
  _QWORD *v10; // [xsp+8h] [xbp-38h]

  v4 = (_QWORD *)a2;
  if ( !(unsigned int)block_has_only_binders(a1, a2, a3) )
    sub_100522860();
  if ( !v4 )
    return 0;
  v5 = 0;
  v6 = 0;
  do
  {
    v7 = (_QWORD *)v4[1];
    if ( v7 )
    {
      *v7 = *v4;
      v4[1] = 0;
    }
    sub_1003BB900(&v9, v4, v4, v6, v5, a3 | 0x400u, 0);
    v9 = v4;
    v10 = v4;
    block_append(&v9, v6, v5);
    v6 = (__int64)v9;
    v5 = (__int64)v10;
    v4 = v7;
  }
  while ( v7 );
  return v6;
}

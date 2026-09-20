// _block_bind_referenced @ 0x1003b8af4
__int64 __fastcall block_bind_referenced(__int64 *a1, __int64 a2, __int64 a3, __int64 a4, int a5)
{
  _QWORD *v8; // x22
  _QWORD *v9; // x23
  _QWORD *v10; // x24
  _QWORD *v12; // [xsp+0h] [xbp-40h] BYREF
  _QWORD *v13; // [xsp+8h] [xbp-38h]

  v8 = (_QWORD *)a2;
  if ( !(unsigned int)block_has_only_binders(a1, a2, a5) )
    sub_100522838();
  if ( v8 )
  {
    do
    {
      v9 = (_QWORD *)v8[1];
      if ( v9 )
      {
        *v9 = *v8;
        v8[1] = 0;
      }
      if ( (unsigned int)sub_1003BB900(&v12, v8, v8, a3, a4, a5 | 0x400u, 0) )
      {
        v12 = v8;
        v13 = v8;
        block_append(&v12, a3, a4);
        a3 = (__int64)v12;
        a4 = (__int64)v13;
      }
      else
      {
        do
        {
          v10 = (_QWORD *)*v8;
          sub_1003B8DC4(v8);
          v8 = v10;
        }
        while ( v10 );
      }
      v8 = v9;
    }
    while ( v9 );
  }
  return a3;
}

// _ssh_x25519_init @ 0x1003ff5e0
_QWORD *__fastcall ssh_x25519_init(
        __int64 a1,
        __int64 a2,
        __int64 a3,
        __int64 a4,
        __int64 a5,
        __int64 a6,
        __int64 a7,
        __int64 a8,
        __int64 a9,
        __int64 a10)
{
  _QWORD *v10; // x19
  __int64 v11; // x0
  __int64 v12; // x20
  int v13; // w21
  __int64 v15; // [xsp+8h] [xbp-28h] BYREF

  v10 = calloc(1u, 0x28u);
  if ( v10 )
  {
    v11 = sub_1002CC13C(948, 0);
    if ( !v11 )
      goto LABEL_8;
    v12 = v11;
    if ( (int)sub_1002CCF44() <= 0 )
    {
      sub_1002CC308(v12);
      goto LABEL_8;
    }
    v13 = sub_1002CCFD0(v12, v10);
    sub_1002CC308(v12);
    if ( v13 <= 0 )
    {
LABEL_8:
      free(v10);
      return 0;
    }
    v15 = 32;
    if ( (int)sub_1002CA9B8(*v10, v10 + 1, &v15) <= 0 )
    {
      sub_1002CA1D0(*v10);
      goto LABEL_8;
    }
  }
  return v10;
}

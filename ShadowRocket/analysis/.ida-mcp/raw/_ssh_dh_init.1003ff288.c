// _ssh_dh_init @ 0x1003ff288
__int64 *__fastcall ssh_dh_init(__int64 a1, int a2, __int64 a3, int a4)
{
  __int64 *v8; // x19
  __int64 v9; // x25
  __int64 v10; // x24
  __int64 v11; // x26
  __int64 v12; // x27
  __int64 v13; // x0

  v8 = (__int64 *)calloc(1u, 0x28u);
  if ( v8 )
  {
    v9 = sub_100251C08();
    *v8 = v9;
    v10 = sub_100251C08();
    v8[1] = v10;
    v11 = sub_100251C08();
    v8[2] = v11;
    v12 = sub_100251C08();
    v8[3] = v12;
    v13 = sub_10025341C();
    v8[4] = v13;
    if ( v9 && v10 && v11 && v12 && v13 )
    {
      sub_100252784(a1, a2, v9);
      sub_100252784(a3, a4, v10);
    }
    else
    {
      ssh_dh_free(v8);
      return 0;
    }
  }
  return v8;
}

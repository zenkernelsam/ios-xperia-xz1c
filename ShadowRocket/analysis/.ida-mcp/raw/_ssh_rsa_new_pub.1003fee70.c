// _ssh_rsa_new_pub @ 0x1003fee70
_QWORD *__fastcall ssh_rsa_new_pub(__int64 a1, int a2, __int64 a3, int a4)
{
  _QWORD *v8; // x19
  __int64 v9; // x0
  __int64 v10; // x23
  __int64 v11; // x25
  __int64 v12; // x26

  v8 = malloc(8u);
  if ( v8 )
  {
    v9 = sub_100275748();
    *v8 = v9;
    if ( v9 )
    {
      v10 = v9;
      v11 = sub_100251C08();
      v12 = sub_100251C08();
      sub_100252784(a1, a2, v11);
      sub_100252784(a3, a4, v12);
      sub_100276200(v10, v12, v11, 0);
    }
    else
    {
      free(v8);
      return 0;
    }
  }
  return v8;
}

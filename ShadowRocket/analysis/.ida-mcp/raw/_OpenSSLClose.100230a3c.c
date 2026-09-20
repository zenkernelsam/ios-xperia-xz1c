// _OpenSSLClose @ 0x100230a3c
void __fastcall OpenSSLClose(_QWORD *a1, __int64 a2)
{
  __int64 v3; // x0
  __int64 v4; // x0
  void *v5; // x0
  void *v6; // x0

  if ( a1 )
  {
    v3 = *a1;
    if ( v3 )
    {
      sub_10035C924(v3);
      sub_10035B800(*a1);
      *a1 = 0;
    }
    v4 = a1[1];
    if ( v4 )
    {
      sub_10035A4A0(v4, a2);
      a1[1] = 0;
    }
    v5 = (void *)a1[3];
    if ( v5 )
    {
      free(v5);
      a1[3] = 0;
    }
    v6 = (void *)a1[7];
    if ( v6 )
    {
      free(v6);
      a1[7] = 0;
    }
    a1[8] = 0;
  }
}

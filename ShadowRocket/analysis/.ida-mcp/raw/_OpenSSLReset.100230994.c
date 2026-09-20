// _OpenSSLReset @ 0x100230994
__int64 __fastcall OpenSSLReset(_QWORD *a1)
{
  __int64 v2; // x22
  __int64 v3; // x21
  __int64 v4; // x20

  v2 = a1[2];
  v3 = *a1;
  v4 = sub_10035BAC0(*a1);
  sub_1002A2FA4();
  a1[2] = 0;
  sub_10035C924(v3);
  sub_10035B800(v3);
  *a1 = sub_10035A968(a1[1]);
  a1[2] = v2;
  sub_100230908(a1);
  if ( a1[3] )
    sub_10035F570(*a1, sub_100230474);
  sub_1002A3AA8(v4, a1);
  sub_10035B988(*a1, v4, v4);
  return sub_10035F014(*a1, 1, a1);
}

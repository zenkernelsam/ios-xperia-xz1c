// _tailscale_client_start @ 0x1003a4c4c
__int64 __fastcall tailscale_client_start(__int64 a1)
{
  int *v2; // x21
  int v3; // w8
  unsigned int (__fastcall **v5)(__int64, _QWORD, char *, __int64, _QWORD, _QWORD, _QWORD, int *); // x22
  unsigned int (__fastcall *v6)(__int64, _QWORD, char *, __int64, _QWORD, _QWORD, _QWORD, int *); // x23
  const char *v7; // x20
  int v8; // w0
  char *v9; // x0
  int v10; // w8
  int v11; // w9
  __int64 v12; // x10
  __int64 v13; // x11
  int v15; // [xsp+4h] [xbp-13Ch] BYREF
  char __dst[256]; // [xsp+8h] [xbp-138h] BYREF

  if ( !a1 )
    return 4294967294LL;
  v2 = (int *)(a1 + 535692);
  v3 = *(_DWORD *)(a1 + 535892);
  if ( v3 != 5 && v3 != 0 )
    return 4294967294LL;
  v5 = (unsigned int (__fastcall **)(__int64, _QWORD, char *, __int64, _QWORD, _QWORD, _QWORD, int *))(a1 + 543160);
  sub_1003A4E0C(a1, 1, 0);
  if ( (control_login(*(_QWORD *)(a1 + 8), *(char **)(a1 + 543304)) & 1) != 0 )
  {
    v6 = *v5;
    if ( *v5 )
    {
      v7 = *(const char **)(a1 + 543304);
      v8 = strncmp(v7, "https://", 8u);
      strncpy(__dst, &v7[8 * (v8 == 0)], 0xFFu);
      v9 = strchr(__dst, 47);
      if ( v9 )
      {
        *v9 = 0;
        v6 = *v5;
      }
      v15 = -1;
      if ( !v6(a1, *(_QWORD *)(a1 + 543232), __dst, 443, 0, 0, 0, &v15) )
      {
        v10 = v15;
        if ( (v15 & 0x80000000) == 0 )
        {
          *v2 = v15;
          v11 = v2[49];
          if ( v11 < 1 )
          {
LABEL_18:
            v2[49] = v11 + 1;
            v12 = a1 + 12LL * v11 + 535696;
          }
          else
          {
            v12 = (__int64)(v2 + 1);
            v13 = (unsigned int)v2[49];
            while ( (*(_BYTE *)(v12 + 10) & 1) != 0 )
            {
              v12 += 12;
              if ( !--v13 )
              {
                if ( v11 > 15 )
                  goto LABEL_20;
                goto LABEL_18;
              }
            }
          }
          *(_DWORD *)v12 = v10;
          *(_DWORD *)(v12 + 4) = 0;
          *(_WORD *)(v12 + 8) = 0;
          *(_BYTE *)(v12 + 10) = 1;
LABEL_20:
          sub_1003A48D8(a1, 2, "control TCP connection opened");
        }
      }
    }
    return 0;
  }
  else
  {
    sub_1003A4E0C(a1, 6, 0);
    return 4294967292LL;
  }
}

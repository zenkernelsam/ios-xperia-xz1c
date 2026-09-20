// _nghttp2_hd_deflate_init2 @ 0x100454794
__int64 __fastcall nghttp2_hd_deflate_init2(__int64 a1, unsigned __int64 a2, __int64 a3)
{
  __int64 v5; // x21
  char v6; // w8

  v5 = sub_100454804(a1, a3);
  if ( !(_DWORD)v5 )
  {
    bzero((void *)(a1 + 64), 0x400u);
    if ( a2 > 0xFFF )
    {
      v6 = 0;
    }
    else
    {
      *(_QWORD *)(a1 + 48) = a2;
      v6 = 1;
    }
    *(_BYTE *)(a1 + 1104) = v6;
    *(_QWORD *)(a1 + 1088) = a2;
    *(_QWORD *)(a1 + 1096) = 0xFFFFFFFFLL;
  }
  return v5;
}

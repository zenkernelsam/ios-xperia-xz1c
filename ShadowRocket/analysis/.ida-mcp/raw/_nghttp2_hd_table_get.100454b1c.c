// _nghttp2_hd_table_get @ 0x100454b1c
__int64 __usercall nghttp2_hd_table_get@<X0>(__int64 result@<X0>, unsigned __int64 a2@<X1>, __int64 a3@<X8>)
{
  char *v4; // x8

  if ( *(_QWORD *)(result + 24) + 61LL <= a2 )
    sub_1005250D0();
  if ( a2 < 0x3D )
  {
    v4 = (char *)&unk_100732808 + 128 * a2;
    *(_QWORD *)a3 = v4;
    *(_QWORD *)(a3 + 8) = v4 + 40;
    *(_DWORD *)(a3 + 16) = *((_DWORD *)v4 + 30);
    *(_BYTE *)(a3 + 20) = 0;
  }
  else
  {
    result = sub_100454B90();
    *(_OWORD *)a3 = *(_OWORD *)result;
    *(_QWORD *)(a3 + 16) = *(_QWORD *)(result + 16);
  }
  return result;
}

// _nghttp3_qpack_decoder_emit_indexed_name @ 0x10046b9e4
__int64 __fastcall nghttp3_qpack_decoder_emit_indexed_name(__int64 a1, __int64 a2, __int64 a3)
{
  int v5; // w8
  unsigned __int64 v6; // x1
  unsigned __int64 v7; // x8
  __int64 v8; // x0
  __int64 v9; // x8
  __int64 v10; // x19
  __int64 v11; // t1
  char *v13; // x8
  __int64 v14; // t1

  v5 = *(_DWORD *)(a2 + 124);
  v6 = *(_QWORD *)(a2 + 112);
  if ( v5 )
  {
    v7 = *(_QWORD *)(a1 + 96);
    if ( v6 >= v7 || v7 + ~v6 >= *(_QWORD *)(a1 + 40) )
      return 4294966895LL;
    v8 = nghttp3_qpack_context_dtable_get(a1, v6);
    v9 = *(_QWORD *)v8;
    v11 = *(_QWORD *)(a2 + 80);
    v10 = a2 + 80;
    *(_QWORD *)a3 = *(_QWORD *)v8;
    *(_QWORD *)(a3 + 8) = v11;
    *(_DWORD *)(a3 + 16) = *(_DWORD *)(v8 + 16);
    *(_BYTE *)(a3 + 20) = *(_DWORD *)(v10 + 40) != 0;
    nghttp3_rcbuf_incref(v9);
  }
  else
  {
    v13 = (char *)&unk_1007FF3D8 + 72 * v6;
    v14 = *(_QWORD *)(a2 + 80);
    v10 = a2 + 80;
    *(_QWORD *)a3 = v13;
    *(_QWORD *)(a3 + 8) = v14;
    *(_DWORD *)(a3 + 16) = *((_DWORD *)v13 + 16);
    *(_BYTE *)(a3 + 20) = *(_DWORD *)(v10 + 40) != 0;
  }
  *(_QWORD *)v10 = 0;
  return 0;
}

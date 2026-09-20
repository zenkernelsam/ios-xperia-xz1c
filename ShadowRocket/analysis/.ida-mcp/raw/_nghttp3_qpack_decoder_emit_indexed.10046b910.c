// _nghttp3_qpack_decoder_emit_indexed @ 0x10046b910
__int64 __fastcall nghttp3_qpack_decoder_emit_indexed(__int64 result, __int64 a2, __int64 a3)
{
  int v4; // w8
  unsigned __int64 v5; // x1
  __int64 v6; // x0
  __int64 v7; // x8
  char *v8; // x8

  v4 = *(_DWORD *)(a2 + 124);
  v5 = *(_QWORD *)(a2 + 112);
  if ( v4 )
  {
    v6 = nghttp3_qpack_context_dtable_get(result, v5);
    v7 = *(_QWORD *)(v6 + 16);
    *(_OWORD *)a3 = *(_OWORD *)v6;
    *(_QWORD *)(a3 + 16) = v7;
    nghttp3_rcbuf_incref(*(_QWORD *)a3);
    return nghttp3_rcbuf_incref(*(_QWORD *)(a3 + 8));
  }
  else
  {
    v8 = (char *)&unk_1007FF3D8 + 72 * v5;
    *(_QWORD *)a3 = v8;
    *(_QWORD *)(a3 + 8) = v8 + 32;
    *(_DWORD *)(a3 + 16) = *((_DWORD *)v8 + 16);
    *(_BYTE *)(a3 + 20) = 0;
  }
  return result;
}

// _nghttp3_qpack_decoder_emit_literal @ 0x10046baa4
__int64 __fastcall nghttp3_qpack_decoder_emit_literal(__int64 a1, __int64 a2, __int64 a3)
{
  __int128 v5; // q0
  __int64 result; // x0

  v5 = *(_OWORD *)(a2 + 72);
  *(_OWORD *)a3 = v5;
  result = sub_100467F08(*(_QWORD *)(v5 + 8), *(_QWORD *)(v5 + 16));
  *(_DWORD *)(a3 + 16) = result;
  *(_BYTE *)(a3 + 20) = *(_DWORD *)(a2 + 120) != 0;
  *(_QWORD *)(a2 + 72) = 0;
  *(_QWORD *)(a2 + 80) = 0;
  return result;
}

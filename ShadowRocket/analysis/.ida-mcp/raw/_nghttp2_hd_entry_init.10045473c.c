// _nghttp2_hd_entry_init @ 0x10045473c
__int64 __fastcall nghttp2_hd_entry_init(__int64 a1, __int64 a2)
{
  __int64 v3; // x10
  __int64 v4; // x8
  __int64 v5; // x9
  __int64 v6; // x11
  __int64 v7; // x10
  __int64 v8; // x12
  char v9; // w13

  v3 = *(_QWORD *)(a2 + 8);
  v5 = *(_QWORD *)(*(_QWORD *)a2 + 16LL);
  v4 = *(_QWORD *)(*(_QWORD *)a2 + 24LL);
  v6 = *(_QWORD *)(a2 + 16);
  v8 = *(_QWORD *)(v3 + 16);
  v7 = *(_QWORD *)(v3 + 24);
  v9 = *(_BYTE *)(a2 + 20);
  *(_OWORD *)a1 = *(_OWORD *)a2;
  *(_QWORD *)(a1 + 16) = v6;
  *(_QWORD *)(a1 + 24) = v5;
  *(_QWORD *)(a1 + 32) = v8;
  *(_QWORD *)(a1 + 40) = v4;
  *(_QWORD *)(a1 + 48) = v7;
  *(_BYTE *)(a1 + 56) = v9;
  *(_QWORD *)(a1 + 64) = 0;
  *(_QWORD *)(a1 + 72) = 0;
  nghttp2_rcbuf_incref(*(_QWORD *)a1);
  return nghttp2_rcbuf_incref(*(_QWORD *)(a1 + 8));
}

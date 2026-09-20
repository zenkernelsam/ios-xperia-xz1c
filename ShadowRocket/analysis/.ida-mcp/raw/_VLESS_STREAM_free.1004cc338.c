// _VLESS_STREAM_free @ 0x1004cc338
void __fastcall VLESS_STREAM_free(__int64 a1, __int64 a2)
{
  __int64 v3; // x0
  __int64 v4; // x0
  __int64 v5; // x0
  __int64 v6; // x0

  if ( a1 )
  {
    v3 = *(_QWORD *)(a1 + 16);
    if ( v3 )
      VLESS_ENC_free(v3, a2);
    v4 = *(_QWORD *)(a1 + 8);
    if ( v4 )
      VLESS_ENC_CTX_free(v4);
    v5 = *(_QWORD *)(a1 + 32);
    if ( v5 && (*(_BYTE *)(a1 + 40) & 0x80) != 0 )
      sub_10035B800(v5);
    v6 = *(_QWORD *)(a1 + 24);
    if ( v6 )
      sub_10035A4A0(v6, a2);
    if ( *(_QWORD *)a1 )
      VLESS_VISION_free(*(void **)a1);
    free(*(void **)(a1 + 80));
    free(*(void **)(a1 + 104));
    free(*(void **)(a1 + 136));
    free(*(void **)(a1 + 152));
    free(*(void **)(a1 + 184));
    free(*(void **)(a1 + 216));
    free((void *)a1);
  }
}

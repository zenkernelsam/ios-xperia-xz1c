// _VLESS_STREAM_enable_vision @ 0x1004cc290
__int64 __fastcall VLESS_STREAM_enable_vision(__int64 a1, __int64 a2)
{
  void *v4; // x0
  __int64 v5; // x0
  __int64 v7; // d0

  if ( a1 && a2 )
  {
    *(_QWORD *)(a1 + 48) = 0;
    *(_DWORD *)(a1 + 40) &= 0xFFFFFF87;
    v4 = *(void **)a1;
    if ( *(_QWORD *)a1 )
    {
      VLESS_VISION_free(v4);
      *(_QWORD *)a1 = 0;
    }
    v5 = VLESS_VISION_new(a2);
    *(_QWORD *)a1 = v5;
    if ( v5 )
    {
      VLESS_VISION_set_enable_xtls(v5, *(_DWORD *)(a1 + 40) & 1);
      VLESS_VISION_set_is_tls(*(_QWORD *)a1, (*(_DWORD *)(a1 + 40) >> 1) & 1);
      VLESS_VISION_set_client(*(_QWORD *)a1, (*(_DWORD *)(a1 + 40) >> 2) & 1);
      return 0;
    }
    v7 = 4294967294LL;
    goto LABEL_10;
  }
  if ( a1 )
  {
    v7 = 0xFFFFFFFFLL;
LABEL_10:
    *(_QWORD *)(a1 + 48) = v7;
  }
  return 0xFFFFFFFFLL;
}

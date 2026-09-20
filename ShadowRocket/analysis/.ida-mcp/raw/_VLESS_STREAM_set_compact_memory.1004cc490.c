// _VLESS_STREAM_set_compact_memory @ 0x1004cc490
__int64 __fastcall VLESS_STREAM_set_compact_memory(__int64 result, int a2)
{
  int v2; // w8

  if ( result )
  {
    v2 = *(_DWORD *)(result + 40);
    if ( a2 )
    {
      *(_DWORD *)(result + 40) = v2 | 0x2000;
      return sub_1004CBFD4();
    }
    else
    {
      *(_DWORD *)(result + 40) = v2 & 0xFFFFDFFF;
    }
  }
  return result;
}

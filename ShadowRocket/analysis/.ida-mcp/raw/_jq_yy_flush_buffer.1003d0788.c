// _jq_yy_flush_buffer @ 0x1003d0788
__int64 __fastcall jq_yy_flush_buffer(__int64 result, __int64 a2)
{
  __int64 v2; // x8
  __int64 v3; // x9
  __int64 v4; // x9
  __int64 v5; // x10
  _BYTE *v6; // x10

  if ( result )
  {
    *(_DWORD *)(result + 28) = 0;
    **(_BYTE **)(result + 8) = 0;
    *(_BYTE *)(*(_QWORD *)(result + 8) + 1LL) = 0;
    *(_QWORD *)(result + 16) = *(_QWORD *)(result + 8);
    *(_DWORD *)(result + 40) = 1;
    *(_DWORD *)(result + 56) = 0;
    v2 = *(_QWORD *)(a2 + 40);
    if ( v2 )
      v3 = *(_QWORD *)(v2 + 8LL * *(_QWORD *)(a2 + 24));
    else
      v3 = 0;
    if ( v3 == result )
    {
      v4 = *(_QWORD *)(a2 + 24);
      v5 = *(_QWORD *)(v2 + 8 * v4);
      *(_DWORD *)(a2 + 52) = *(_DWORD *)(v5 + 28);
      v6 = *(_BYTE **)(v5 + 16);
      *(_QWORD *)(a2 + 64) = v6;
      *(_QWORD *)(a2 + 128) = v6;
      *(_QWORD *)(a2 + 8) = **(_QWORD **)(v2 + 8 * v4);
      *(_BYTE *)(a2 + 48) = *v6;
    }
  }
  return result;
}

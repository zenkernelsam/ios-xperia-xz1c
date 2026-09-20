// _magicsock_handle_stun @ 0x10039e37c
double __fastcall magicsock_handle_stun(__int64 a1, __int64 a2, __int64 a3, unsigned __int64 a4)
{
  double result; // d0
  __int128 v9; // [xsp+4h] [xbp-3Ch] BYREF
  int v10; // [xsp+14h] [xbp-2Ch]

  if ( a1
    && a3
    && (unsigned int)stun_parse_binding_response(a3, a4, &v9)
    && a4 >= 0x14
    && (*(_BYTE *)(a1 + 586094) & 1) != 0
    && *(_QWORD *)(a3 + 8) == *(_QWORD *)(a1 + 586082)
    && *(_DWORD *)(a3 + 16) == (unsigned __int64)*(unsigned int *)(a1 + 586090) )
  {
    result = *(double *)&v9;
    *(_OWORD *)(a1 + 263832) = v9;
    *(_DWORD *)(a1 + 263848) = v10;
    *(_BYTE *)(a1 + 263852) = 1;
    *(_BYTE *)(a1 + 586094) = 0;
  }
  return result;
}

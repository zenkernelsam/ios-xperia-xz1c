// _wireguard_get_message_type @ 0x100521f84
__int64 __fastcall wireguard_get_message_type(__int64 a1, unsigned int *a2, unsigned __int64 a3)
{
  __int64 v3; // x8
  __int64 v4; // x9
  _DWORD *v5; // x10
  __int64 v6; // x9

  if ( a3 < 0x20 )
    goto LABEL_15;
  v3 = *a2;
  if ( *(_BYTE *)(a1 + 176) == 1 )
  {
    v4 = 0;
    v5 = (_DWORD *)(a1 + 208);
    while ( *(v5 - 1) > (unsigned int)v3 || *v5 < (unsigned int)v3 )
    {
      ++v4;
      v5 -= 2;
      if ( v4 == 4 )
      {
        LODWORD(v3) = 0;
        goto LABEL_13;
      }
    }
    LOBYTE(v3) = 4;
    if ( !(_DWORD)v4 )
      return (unsigned __int8)v3;
    LODWORD(v3) = 4 - v4;
LABEL_13:
    v6 = qword_10060B4D8[(unsigned int)v3];
  }
  else
  {
    if ( (unsigned int)v3 > 0xFF )
    {
LABEL_15:
      LOBYTE(v3) = 0;
      return (unsigned __int8)v3;
    }
    if ( (_DWORD)v3 == 4 )
    {
      LOBYTE(v3) = 4;
      return (unsigned __int8)v3;
    }
    if ( (unsigned int)(v3 - 1) > 2 )
      goto LABEL_15;
    v6 = qword_10060B4D8[v3];
  }
  if ( v6 != a3 )
    goto LABEL_15;
  return (unsigned __int8)v3;
}

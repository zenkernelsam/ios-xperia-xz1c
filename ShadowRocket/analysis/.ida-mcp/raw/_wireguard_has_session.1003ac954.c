// _wireguard_has_session @ 0x1003ac954 size=0x78
bool __fastcall wireguard_has_session(_BOOL8 result)
{
  __int64 v1; // x19
  __int64 v2; // x0
  bool v3; // zf
  __int64 v4; // x1

  if ( result )
  {
    v1 = result;
    if ( *(_BYTE *)(result + 408) == 1
      && ((v2 = *(_QWORD *)(result + 416), *(_BYTE *)(v1 + 212) != 1)
        ? (v4 = 180)
        : (!*(_DWORD *)(v1 + 256) ? (v3 = *(_DWORD *)(v1 + 252) == 0) : (v3 = 0),
           !v3 ? (v4 = *(unsigned int *)(v1 + 256)) : (v4 = 180)),
          (wireguard_expired(v2, v4) & 1) == 0) )
    {
      return *(_QWORD *)(v1 + 464) < 0xFFFFFFFFFFFFDFFFLL;
    }
    else
    {
      return 0;
    }
  }
  return result;
}
// _ZSTD_ldm_getMaxNbSeq @ 0x100514b98
unsigned __int64 __fastcall ZSTD_ldm_getMaxNbSeq(_DWORD *a1, unsigned __int64 a2)
{
  if ( *a1 == 1 )
    return a2 / (unsigned int)a1[3];
  else
    return 0;
}

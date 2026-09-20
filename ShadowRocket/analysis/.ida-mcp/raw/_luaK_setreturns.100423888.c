// _luaK_setreturns @ 0x100423888
unsigned __int8 *__fastcall luaK_setreturns(unsigned __int8 *result, _DWORD *a2, int a3)
{
  unsigned __int8 *v3; // x19
  __int64 v4; // x8

  v3 = result;
  if ( *a2 == 14 )
  {
    v4 = *(_QWORD *)(*(_QWORD *)result + 56LL);
    *(_DWORD *)(v4 + 4LL * (int)a2[2]) = (*(_DWORD *)(v4 + 4LL * (int)a2[2]) & 0x7FFFFF | ((unsigned __int16)a3 << 23))
                                       + 0x800000;
    *(_DWORD *)(v4 + 4LL * (int)a2[2]) = *(_DWORD *)(v4 + 4LL * (int)a2[2]) & 0xFFFFC03F | (result[60] << 6);
    result = (unsigned __int8 *)luaK_checkstack((__int64)result, 1);
    ++v3[60];
  }
  else if ( *a2 == 13 )
  {
    *(_DWORD *)(*(_QWORD *)(*(_QWORD *)result + 56LL) + 4LL * (int)a2[2]) = *(_DWORD *)(*(_QWORD *)(*(_QWORD *)result
                                                                                                  + 56LL)
                                                                                      + 4LL * (int)a2[2])
                                                                          & 0xFF803FFF
                                                                          | ((((unsigned int)((a3 << 14) + 0x4000) >> 14)
                                                                            & 0x1FF) << 14);
  }
  return result;
}

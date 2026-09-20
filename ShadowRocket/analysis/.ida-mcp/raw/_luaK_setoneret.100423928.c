// _luaK_setoneret @ 0x100423928
__int64 __fastcall luaK_setoneret(__int64 result, _DWORD *a2)
{
  if ( *a2 == 14 )
  {
    *(_DWORD *)(*(_QWORD *)(*(_QWORD *)result + 56LL) + 4LL * (int)a2[2]) = *(_DWORD *)(*(_QWORD *)(*(_QWORD *)result
                                                                                                  + 56LL)
                                                                                      + 4LL * (int)a2[2])
                                                                          & 0x7FFFFF
                                                                          | 0x1000000;
    *a2 = 12;
  }
  else if ( *a2 == 13 )
  {
    *a2 = 7;
    a2[2] = (unsigned __int8)(*(_DWORD *)(*(_QWORD *)(*(_QWORD *)result + 56LL) + 4LL * (int)a2[2]) >> 6);
  }
  return result;
}

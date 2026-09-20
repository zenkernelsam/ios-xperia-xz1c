// __Z6galExphh @ 0x1003f633c
__int64 __fastcall galExp(__int64 result, int a2)
{
  if ( !a2 )
    return 1;
  if ( (_DWORD)result )
    return expTable[(unsigned __int16)(logTable[(unsigned int)result] * (_WORD)a2) % 0xFFu];
  return result;
}

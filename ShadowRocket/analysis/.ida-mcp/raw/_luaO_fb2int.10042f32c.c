// _luaO_fb2int @ 0x10042f32c
__int64 __fastcall luaO_fb2int(__int64 result)
{
  if ( (unsigned __int8)result >> 3 )
    return (result & 7 | 8) << (((unsigned __int8)result >> 3) - 1);
  else
    return (unsigned int)result;
}

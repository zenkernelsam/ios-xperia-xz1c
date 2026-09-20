// _ssh_aead_set_iv @ 0x1003fea78
__int64 __fastcall ssh_aead_set_iv(_QWORD *a1, __int64 a2, __int64 a3)
{
  __int64 result; // x0

  if ( !a1 )
    return 0xFFFFFFFFLL;
  result = 0xFFFFFFFFLL;
  if ( a3 == 12 && a2 && *a1 )
  {
    if ( (unsigned int)sub_1002660C0(*a1, a1[1], 0, 0, 0, *((unsigned int *)a1 + 5))
      && (unsigned int)sub_10026651C(*a1, 9, 12, 0) )
    {
      if ( (unsigned int)sub_1002660C0(*a1, 0, 0, a1 + 3, a2, *((unsigned int *)a1 + 5)) )
        return 0;
      else
        return 0xFFFFFFFFLL;
    }
    else
    {
      return 0xFFFFFFFFLL;
    }
  }
  return result;
}

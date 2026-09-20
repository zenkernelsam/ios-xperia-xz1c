// _memp_free @ 0x10043fb1c
__int64 __fastcall memp_free(__int64 result, _QWORD *a2)
{
  _QWORD *v2; // x8

  if ( (unsigned int)result <= 7 )
  {
    if ( a2 )
    {
      v2 = (_QWORD *)*((_QWORD *)*(&memp_pools + (unsigned int)result) + 2);
      *a2 = *v2;
      *v2 = a2;
    }
  }
  return result;
}

// _llhttp__internal_execute @ 0x1004198ac
__int64 __fastcall llhttp__internal_execute(__int64 a1, __int64 a2, __int64 a3)
{
  __int64 result; // x0
  unsigned int v6; // w0
  __int64 v7; // x1

  result = *(unsigned int *)(a1 + 24);
  if ( !(_DWORD)result )
  {
    if ( *(_QWORD *)(a1 + 8) )
      *(_QWORD *)(a1 + 8) = a2;
    v6 = sub_100419930(a1, a2, a3);
    if ( v6 )
    {
      *(_QWORD *)(a1 + 56) = v6;
      v7 = *(_QWORD *)(a1 + 8);
      if ( v7 )
      {
        result = (*(__int64 (__fastcall **)(__int64, __int64, __int64))(a1 + 16))(a1, v7, a3);
        if ( (_DWORD)result )
        {
          *(_DWORD *)(a1 + 24) = result;
          *(_QWORD *)(a1 + 40) = a3;
        }
      }
      else
      {
        return 0;
      }
    }
    else
    {
      return *(unsigned int *)(a1 + 24);
    }
  }
  return result;
}

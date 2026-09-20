// _masque_set_state @ 0x100447750
__int64 __fastcall masque_set_state(__int64 result, int a2)
{
  __int64 (__fastcall *v2)(_QWORD); // x2

  if ( result && *(_DWORD *)(result + 144) != a2 )
  {
    *(_DWORD *)(result + 144) = a2;
    v2 = *(__int64 (__fastcall **)(_QWORD))(result + 120);
    if ( v2 )
      return v2(*(_QWORD *)(result + 96));
  }
  return result;
}

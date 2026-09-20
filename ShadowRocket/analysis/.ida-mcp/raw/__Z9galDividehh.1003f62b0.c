// __Z9galDividehh @ 0x1003f62b0
__int64 __fastcall galDivide(__int64 result, int a2)
{
  int v2; // w9
  int v3; // w8
  bool v4; // vf
  int v5; // w8
  void *exception; // x19

  if ( (_DWORD)result )
  {
    if ( !a2 )
    {
      exception = __cxa_allocate_exception(0x10u);
      sub_1003F4998(exception, "Argument 'divisor' is 0");
      __cxa_throw(
        exception,
        (struct type_info *)&`typeinfo for'std::invalid_argument,
        (void (__fastcall *)(void *))&std::invalid_argument::~invalid_argument);
    }
    v2 = logTable[(unsigned int)result];
    v3 = logTable[a2];
    v4 = __OFSUB__(v2, v3);
    v5 = v2 - v3;
    if ( v5 < 0 != v4 )
      v5 += 255;
    return expTable[v5];
  }
  return result;
}

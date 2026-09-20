// _masque_result_string @ 0x100447594
const char *__fastcall masque_result_string(unsigned int a1)
{
  if ( a1 != 0 && a1 < 0xFFFFFFF6 )
    return "unknown";
  else
    return off_100732730[a1 + 10];
}

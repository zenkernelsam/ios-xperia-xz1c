// -[DLWScriptItemGroup count] @ 0x100086760
unsigned __int64 __cdecl -[DLWScriptItemGroup count](DLWScriptItemGroup *self, SEL a2)
{
  void *dic; // x0

  dic = self->_dic;
  if ( !dic )
    dic = self->_arr;
  return (unsigned __int64)objc_msgSend(dic, "count");
}

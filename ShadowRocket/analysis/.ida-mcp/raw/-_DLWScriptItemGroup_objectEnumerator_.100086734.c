// -[DLWScriptItemGroup objectEnumerator] @ 0x100086734
id __cdecl -[DLWScriptItemGroup objectEnumerator](DLWScriptItemGroup *self, SEL a2)
{
  void *dic; // x0

  dic = self->_dic;
  if ( !dic )
    dic = self->_arr;
  return objc_autoreleaseReturnValue(objc_retainAutoreleasedReturnValue(objc_msgSend(dic, "objectEnumerator")));
}

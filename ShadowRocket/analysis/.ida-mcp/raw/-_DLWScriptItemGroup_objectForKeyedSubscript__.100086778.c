// -[DLWScriptItemGroup objectForKeyedSubscript:] @ 0x100086778
id __cdecl -[DLWScriptItemGroup objectForKeyedSubscript:](DLWScriptItemGroup *self, SEL a2, id a3)
{
  if ( a3 )
    return objc_autoreleaseReturnValue(objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](self->_dic, "objectForKeyedSubscript:")));
  else
    return objc_autoreleaseReturnValue(0);
}

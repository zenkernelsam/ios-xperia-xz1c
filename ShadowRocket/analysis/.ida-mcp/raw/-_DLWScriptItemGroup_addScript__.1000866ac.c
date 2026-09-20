// -[DLWScriptItemGroup addScript:] @ 0x1000866ac
void __cdecl -[DLWScriptItemGroup addScript:](DLWScriptItemGroup *self, SEL a2, id a3)
{
  id v4; // x19
  NSMutableDictionary *dic; // x20
  void *v6; // x21

  v4 = objc_retain(a3);
  if ( ((unsigned int)objc_msgSend(v4, "isHTTPRequest") & 1) != 0 || (unsigned int)objc_msgSend(v4, "isHTTPResponse") )
  {
    -[NSMutableArray addObject:](self->_arr, "addObject:", v4);
  }
  else
  {
    dic = self->_dic;
    v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "name"));
    -[NSMutableDictionary setObject:forKeyedSubscript:](dic, "setObject:forKeyedSubscript:", v4, v6);
    objc_release(v6);
  }
  objc_release(v4);
}

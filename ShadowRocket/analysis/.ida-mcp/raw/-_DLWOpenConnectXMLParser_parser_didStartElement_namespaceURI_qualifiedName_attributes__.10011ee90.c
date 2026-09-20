// -[DLWOpenConnectXMLParser parser:didStartElement:namespaceURI:qualifiedName:attributes:] @ 0x10011ee90
void __cdecl -[DLWOpenConnectXMLParser parser:didStartElement:namespaceURI:qualifiedName:attributes:](
        DLWOpenConnectXMLParser *self,
        SEL a2,
        id a3,
        id a4,
        id a5,
        id a6,
        id a7)
{
  id v9; // x19
  NSMutableArray *stack; // x22
  id v11; // x23
  void *v12; // x21
  void *v13; // x22
  void *v14; // x23
  __int64 v15; // x0
  NSMutableArray *v16; // x24
  NSMutableString *v17; // x0
  NSMutableString *currentText; // x8

  v9 = objc_retain(a4);
  stack = self->_stack;
  v11 = objc_retain(a7);
  v12 = objc_retainAutoreleasedReturnValue(-[NSMutableArray lastObject](stack, "lastObject"));
  v13 = objc_retainAutoreleasedReturnValue(+[NSMutableDictionary dictionary](&OBJC_CLASS___NSMutableDictionary, "dictionary"));
  objc_msgSend(v13, "addEntriesFromDictionary:", v11);
  objc_release(v11);
  v14 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "objectForKeyedSubscript:", v9));
  if ( v14 )
  {
    v15 = objc_opt_class(&OBJC_CLASS___NSMutableArray);
    if ( (objc_opt_isKindOfClass(v14, v15) & 1) != 0 )
    {
      objc_msgSend(v14, "addObject:", v13);
    }
    else
    {
      v16 = objc_retainAutoreleasedReturnValue(+[NSMutableArray arrayWithObjects:](&OBJC_CLASS___NSMutableArray, "arrayWithObjects:", v14, v13, 0));
      objc_msgSend(v12, "setObject:forKeyedSubscript:", v16, v9);
      objc_release(v16);
    }
  }
  else
  {
    objc_msgSend(v12, "setObject:forKeyedSubscript:", v13, v9);
  }
  -[NSMutableArray addObject:](self->_stack, "addObject:", v13);
  v17 = objc_retainAutoreleasedReturnValue(+[NSMutableString string](&OBJC_CLASS___NSMutableString, "string"));
  currentText = self->_currentText;
  self->_currentText = v17;
  objc_release(currentText);
  objc_release(v14);
  objc_release(v13);
  objc_release(v12);
  objc_release(v9);
}

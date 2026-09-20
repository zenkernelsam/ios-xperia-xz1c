// -[DLWOpenConnectXMLParser parser:didEndElement:namespaceURI:qualifiedName:] @ 0x10011f008
void __cdecl -[DLWOpenConnectXMLParser parser:didEndElement:namespaceURI:qualifiedName:](
        DLWOpenConnectXMLParser *self,
        SEL a2,
        id a3,
        id a4,
        id a5,
        id a6)
{
  id v7; // x19
  void *v8; // x20
  NSMutableString *currentText; // x22
  NSCharacterSet *v10; // x23
  void *v11; // x22
  void *v12; // x23
  void *v13; // x24
  void *v14; // x24
  __int64 v15; // x0
  NSMutableString *v16; // x0
  NSMutableString *v17; // x8
  NSDictionary *v18; // x0
  NSDictionary *result; // x8

  v7 = objc_retain(a4);
  v8 = objc_retainAutoreleasedReturnValue(-[NSMutableArray lastObject](self->_stack, "lastObject"));
  -[NSMutableArray removeLastObject](self->_stack, "removeLastObject");
  currentText = self->_currentText;
  v10 = objc_retainAutoreleasedReturnValue(
          +[NSCharacterSet whitespaceAndNewlineCharacterSet](
            &OBJC_CLASS___NSCharacterSet,
            "whitespaceAndNewlineCharacterSet"));
  v11 = objc_retainAutoreleasedReturnValue(-[NSMutableString stringByTrimmingCharactersInSet:](currentText, "stringByTrimmingCharactersInSet:", v10));
  objc_release(v10);
  if ( objc_msgSend(v11, "length") )
    objc_msgSend(v8, "setObject:forKeyedSubscript:", v11, CFSTR("_text"));
  v12 = objc_retainAutoreleasedReturnValue(-[NSMutableArray lastObject](self->_stack, "lastObject"));
  if ( objc_msgSend(v8, "count") == (void *)1 )
  {
    v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "objectForKeyedSubscript:", CFSTR("_text")));
    objc_release(v13);
    if ( v13 )
    {
      v14 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "objectForKeyedSubscript:", v7));
      v15 = objc_opt_class(&OBJC_CLASS___NSMutableArray);
      if ( (objc_opt_isKindOfClass(v14, v15) & 1) != 0 )
        objc_msgSend(v14, "replaceObjectAtIndex:withObject:", (char *)objc_msgSend(v14, "count") - 1, v11);
      else
        objc_msgSend(v12, "setObject:forKeyedSubscript:", v11, v7);
      objc_release(v14);
    }
  }
  v16 = objc_retainAutoreleasedReturnValue(+[NSMutableString string](&OBJC_CLASS___NSMutableString, "string"));
  v17 = self->_currentText;
  self->_currentText = v16;
  objc_release(v17);
  if ( -[NSMutableArray count](self->_stack, "count") == (void *)1 )
  {
    v18 = objc_retainAutoreleasedReturnValue(-[NSMutableArray firstObject](self->_stack, "firstObject"));
    result = self->_result;
    self->_result = v18;
    objc_release(result);
  }
  objc_release(v12);
  objc_release(v11);
  objc_release(v8);
  objc_release(v7);
}

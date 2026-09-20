// -[DLWOpenConnectXMLParser parseData:] @ 0x10011edc4
id __cdecl -[DLWOpenConnectXMLParser parseData:](DLWOpenConnectXMLParser *self, SEL a2, id a3)
{
  id v4; // x22
  void *v5; // x21
  NSMutableArray *v6; // x0
  NSMutableArray *stack; // x8
  void *v8; // x20
  NSDictionary *v9; // x19
  NSDictionary *v10; // x0

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(+[NSMutableDictionary dictionary](&OBJC_CLASS___NSMutableDictionary, "dictionary"));
  v6 = objc_retainAutoreleasedReturnValue(+[NSMutableArray arrayWithObject:](&OBJC_CLASS___NSMutableArray, "arrayWithObject:", v5));
  stack = self->_stack;
  self->_stack = v6;
  objc_release(stack);
  objc_release(v5);
  v8 = objc_msgSend(objc_alloc((Class)&OBJC_CLASS___NSXMLParser), "initWithData:", v4);
  objc_release(v4);
  objc_msgSend(v8, "setDelegate:", self);
  objc_msgSend(v8, "parse");
  v9 = self->_result;
  v10 = objc_retainAutoreleaseReturnValue(v9);
  objc_release(v8);
  return v9;
}

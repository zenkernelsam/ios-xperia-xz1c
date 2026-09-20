// -[DLWHTTPHeaderField initWithName:value:] @ 0x100038f7c
DLWHTTPHeaderField *__cdecl -[DLWHTTPHeaderField initWithName:value:](DLWHTTPHeaderField *self, SEL a2, id a3, id a4)
{
  id v7; // x19
  id v8; // x20
  DLWHTTPHeaderField *v9; // x0
  DLWHTTPHeaderField *v10; // x22
  NSMutableArray *v11; // x0
  NSMutableArray *values; // x8
  objc_super v14; // [xsp+0h] [xbp-30h] BYREF

  v7 = objc_retain(a3);
  v8 = objc_retain(a4);
  v14.receiver = self;
  v14.super_class = (Class)&OBJC_CLASS___DLWHTTPHeaderField;
  v9 = -[DLWHTTPHeaderField init](&v14, "init");
  v10 = v9;
  if ( v9 )
  {
    objc_storeStrong((id *)&v9->_name, a3);
    v11 = objc_retainAutoreleasedReturnValue(+[NSMutableArray arrayWithObject:](&OBJC_CLASS___NSMutableArray, "arrayWithObject:", v8));
    values = v10->_values;
    v10->_values = v11;
    objc_release(values);
  }
  objc_release(v8);
  objc_release(v7);
  return v10;
}

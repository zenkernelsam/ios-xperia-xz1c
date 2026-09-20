// -[FMResultSet dealloc] @ 0x10023e2cc
void __cdecl -[FMResultSet dealloc](FMResultSet *self, SEL a2)
{
  NSString *query; // x0
  NSMutableDictionary *columnNameToIndexMap; // x0
  objc_super v5; // [xsp+0h] [xbp-20h] BYREF

  -[FMResultSet close](self, "close");
  query = self->_query;
  self->_query = 0;
  objc_release(query);
  columnNameToIndexMap = self->_columnNameToIndexMap;
  self->_columnNameToIndexMap = 0;
  objc_release(columnNameToIndexMap);
  v5.receiver = self;
  v5.super_class = (Class)&OBJC_CLASS___FMResultSet;
  -[FMResultSet dealloc](&v5, "dealloc");
}

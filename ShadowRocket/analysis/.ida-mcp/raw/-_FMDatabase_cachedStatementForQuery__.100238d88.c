// -[FMDatabase cachedStatementForQuery:] @ 0x100238d88
id __cdecl -[FMDatabase cachedStatementForQuery:](FMDatabase *self, SEL a2, id a3)
{
  void *v3; // x19
  void *v4; // x20
  void *v5; // x21

  v3 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKey:](self->_cachedStatements, "objectForKey:", a3));
  v4 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "objectsPassingTest:", &stru_10071EB90));
  v5 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "anyObject"));
  objc_release(v4);
  objc_release(v3);
  return objc_autoreleaseReturnValue(v5);
}

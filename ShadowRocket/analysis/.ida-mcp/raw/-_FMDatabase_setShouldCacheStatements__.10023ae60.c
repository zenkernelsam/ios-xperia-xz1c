// -[FMDatabase setShouldCacheStatements:] @ 0x10023ae60
void __cdecl -[FMDatabase setShouldCacheStatements:](FMDatabase *self, SEL a2, bool a3)
{
  void *v4; // x20

  self->_shouldCacheStatements = a3;
  if ( !a3
    || !self->_cachedStatements
    && (v4 = objc_retainAutoreleasedReturnValue(+[NSMutableDictionary dictionary](&OBJC_CLASS___NSMutableDictionary, "dictionary")),
        -[FMDatabase setCachedStatements:](self, "setCachedStatements:", v4),
        objc_release(v4),
        !self->_shouldCacheStatements) )
  {
    -[FMDatabase setCachedStatements:](self, "setCachedStatements:", 0);
  }
}

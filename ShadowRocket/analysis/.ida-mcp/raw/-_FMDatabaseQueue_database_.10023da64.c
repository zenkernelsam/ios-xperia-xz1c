// -[FMDatabaseQueue database] @ 0x10023da64
id __cdecl -[FMDatabaseQueue database](FMDatabaseQueue *self, SEL a2)
{
  FMDatabase *db; // x0
  FMDatabase *v4; // x0
  FMDatabase *v5; // x8
  FMDatabase *v6; // x0
  FMDatabase *v7; // x0

  if ( -[FMDatabase isOpen](self->_db, "isOpen") )
    goto LABEL_5;
  db = self->_db;
  if ( !db )
  {
    v4 = objc_retainAutoreleasedReturnValue(
           objc_msgSend(
             objc_msgSend(-[FMDatabaseQueue class](self, "class"), "databaseClass"),
             "databaseWithPath:",
             self->_path));
    v5 = self->_db;
    self->_db = v4;
    objc_release(v5);
    db = self->_db;
  }
  if ( -[FMDatabase openWithFlags:vfs:](db, "openWithFlags:vfs:", (unsigned int)self->_openFlags, self->_vfsName) )
  {
LABEL_5:
    v6 = objc_retain(self->_db);
  }
  else
  {
    NSLog(&CFSTR("FMDatabaseQueue could not reopen database for path %@").isa, self->_path);
    v7 = self->_db;
    self->_db = 0;
    objc_release(v7);
    v6 = 0;
  }
  return objc_autoreleaseReturnValue(v6);
}

// -[MMDB loadAtPath:mmap:] @ 0x100243f28
bool __cdecl -[MMDB loadAtPath:mmap:](MMDB *self, SEL a2, id a3, bool a4)
{
  _BOOL4 v4; // w21
  id v6; // x19
  void *v7; // x0
  __int64 v8; // x1
  int *v9; // x0
  __int64 v10; // x0
  bool v11; // w20

  v4 = a4;
  v6 = objc_retain(a3);
  if ( self->db.filename )
    MMDB_close(&self->db);
  v7 = objc_msgSend(objc_retainAutorelease(v6), "fileSystemRepresentation");
  if ( v4 )
    v8 = 1;
  else
    v8 = 7;
  if ( (unsigned int)MMDB_open(v7, v8, &self->db) )
  {
    -[MMDB setSuccess:](self, "setSuccess:", 0);
    v9 = __error();
    v10 = MMDB_strerror((unsigned int)*v9);
    NSLog(&CFSTR("%s").isa, v10);
  }
  else
  {
    -[MMDB setSuccess:](self, "setSuccess:", 1);
  }
  v11 = -[MMDB success](self, "success");
  objc_release(v6);
  return v11;
}

// -[DLWConfigReader removeMitmObject] @ 0x100106740
bool __cdecl -[DLWConfigReader removeMitmObject](DLWConfigReader *self, SEL a2)
{
  FMDatabase *v3; // x20
  FMDatabase *v4; // x20
  unsigned __int8 v5; // w21
  FMDatabase *v6; // x19

  v3 = objc_retainAutoreleasedReturnValue(-[DLWConfigReader db](self, "db"));
  -[FMDatabase open](v3, "open");
  objc_release(v3);
  v4 = objc_retainAutoreleasedReturnValue(-[DLWConfigReader db](self, "db"));
  v5 = -[FMDatabase executeUpdate:](
         v4,
         "executeUpdate:",
         CFSTR("DELETE FROM config WHERE config MATCH('section:mitm AND (name:ca-p12 OR name:ca-passphrase)')"));
  objc_release(v4);
  v6 = objc_retainAutoreleasedReturnValue(-[DLWConfigReader db](self, "db"));
  -[FMDatabase close](v6, "close");
  objc_release(v6);
  return v5;
}

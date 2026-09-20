// -[DLWMuxSocket connectWithAddress:error:] @ 0x10004deb4
bool __cdecl -[DLWMuxSocket connectWithAddress:error:](DLWMuxSocket *self, SEL a2, id a3, id *a4)
{
  id v5; // x21
  DLWMuxManager *v6; // x20
  DLWMuxConnection *v7; // x0
  DLWMuxConnection *connection; // x8

  v5 = objc_retain(a3);
  v6 = objc_retainAutoreleasedReturnValue(+[DLWMuxManager sharedInstance](&OBJC_CLASS___DLWMuxManager, "sharedInstance"));
  v7 = (DLWMuxConnection *)objc_retainAutoreleasedReturnValue(-[DLWMuxManager connectionWithSocketDelegate:](v6, "connectionWithSocketDelegate:", self));
  connection = self->connection;
  self->connection = v7;
  objc_release(connection);
  objc_release(v6);
  -[DLWMuxConnection setIsDatagram:](self->connection, "setIsDatagram:", self->config & 1);
  -[DLWMuxConnection connectWithServer:address:](self->connection, "connectWithServer:address:", self->server, v5);
  objc_release(v5);
  return 1;
}

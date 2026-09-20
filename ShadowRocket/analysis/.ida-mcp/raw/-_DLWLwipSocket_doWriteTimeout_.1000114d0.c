// -[DLWLwipSocket doWriteTimeout] @ 0x1000114d0
void __cdecl -[DLWLwipSocket doWriteTimeout](DLWLwipSocket *self, SEL a2)
{
  id v3; // x20

  -[DLWLwipSocket endWriteTimeout](self, "endWriteTimeout");
  v3 = objc_retainAutoreleasedReturnValue(-[DLWLwipSocket errorWithCode:message:](self, "errorWithCode:message:", 9, CFSTR("write timeout")));
  -[DLWLwipSocket closeWithError:](self, "closeWithError:", v3);
  objc_release(v3);
}

// -[DLWLwipSocket doConnectTimeout] @ 0x100011058
void __cdecl -[DLWLwipSocket doConnectTimeout](DLWLwipSocket *self, SEL a2)
{
  id v3; // x20

  -[DLWLwipSocket endConnectTimeout](self, "endConnectTimeout");
  v3 = objc_retainAutoreleasedReturnValue(-[DLWLwipSocket errorWithCode:message:](self, "errorWithCode:message:", 5, CFSTR("connect timeout")));
  -[DLWLwipSocket closeWithError:](self, "closeWithError:", v3);
  objc_release(v3);
}

import pytest
from conftest import error_code

@pytest.mark.parametrize('modified,discard',[(False,False),(True,True)])
def test_close(call,doc,modified,discard):
    doc['modified']=modified
    reply,calls=call('document_close',{'document_id':'doc-1','discard_changes':discard},{'document_id':'doc-1','closed':True},'close_document')
    assert reply['structuredContent']['closed'] is True
    assert calls[-1]['arguments']['discard_changes'] is discard

def test_unsaved(call,doc):
    doc['modified']=True
    reply,calls=call('document_close',{'document_id':'doc-1'})
    assert error_code(reply)=='UNSAVED_CHANGES'
    assert not calls

def test_unknown_document(call):
    reply,_=call('document_close',{'document_id':'missing'})
    assert error_code(reply)=='DOCUMENT_NOT_FOUND'

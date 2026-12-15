import pytest
from conftest import error_code

ARGS={'document_id':'doc-1','position':{'x':20,'y':40},'text':'Разрез А–А','height':5,'angle_deg':90}

def test_cyrillic_text(call):
    geometry={k:v for k,v in ARGS.items() if k!='document_id'}
    result={'document_id':'doc-1','objects':[{'object_id':'text-1','type':'text','geometry':geometry}]}
    reply,calls=call('add_text',ARGS,result)
    assert reply['structuredContent']==result
    assert calls[-1]['arguments']==ARGS

@pytest.mark.parametrize('height',[0,-2])
def test_bad_height(call,height):
    reply,calls=call('add_text',{**ARGS,'height':height})
    assert error_code(reply)=='INVALID_ARGUMENT'
    assert not calls

def test_text_failure(call):
    reply,_=call('add_text',ARGS,setup={'errors':{'add_text':{'code':'TEXT_FAILED'}}})
    assert error_code(reply)=='TEXT_FAILED'

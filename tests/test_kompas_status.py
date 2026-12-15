import pytest
from conftest import error_code

@pytest.mark.parametrize('connected,documents', [(True, []), (True, [{'document_id':'doc-1','kind':'drawing'}]), (False, [])])
def test_status(call, connected, documents):
    state = dict(connected=connected, version='v24' if connected else None,
                 reason=None if connected else 'Нет приложения', capabilities=[], documents=documents)
    reply, calls = call('kompas_status', {}, state, 'status')
    assert reply['structuredContent'] == state
    assert calls[-1]['method'] == 'status'

def test_no_arguments(call):
    reply, calls = call('kompas_status', {'unexpected': 1})
    assert error_code(reply) == 'INVALID_ARGUMENT'
    assert calls == []

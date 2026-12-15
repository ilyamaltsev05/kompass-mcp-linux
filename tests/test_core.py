def test_empty_registry(driver):
    result = driver([{"describe": True}])
    assert isinstance(result["replies"][0]["tools"], list)

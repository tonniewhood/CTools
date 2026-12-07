# One executable per module. Add new ones with tools_add_test(<name>),
# which builds test_<name>.c and registers it with CTest.
function(tools_add_test name)
    add_executable(test_${name} test_${name}.c)
    target_link_libraries(test_${name} PRIVATE tools)
    add_test(NAME ${name} COMMAND test_${name})
endfunction()

tools_add_test(hash_map)

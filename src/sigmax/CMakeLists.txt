add_library(
    sigmax STATIC
    binance_api.cpp
    log.cpp
    sigmax_exit_codes.cpp
    mpsc_queue.cpp
    thread_wrapper.cpp
    socket_utils.cpp
    tcp_socket.cpp
    mcast_socket.cpp
    tcp_server.cpp
    client_request.cpp
    client_response.cpp
    market_exchange/me_order.cpp
    market_exchange/matching_engine.cpp
    market_data/market_data_publisher.cpp
    order_server/order_server.cpp
    market_order.cpp
    market_order_book.cpp
    mempool.cpp
    order_type.cpp)
  target_include_directories(sigmax PUBLIC ${CMAKE_CURRENT_SOURCE_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/market_exchange ${CMAKE_CURRENT_SOURCE_DIR}/market_data ${CMAKE_CURRENT_SOURCE_DIR}/order_server)
target_link_libraries(
    sigmax
    PUBLIC fmt::fmt
           spdlog::spdlog
           Tracy::TracyClient
           Boost::asio
           Boost::beast
           Boost::json
           OpenSSL::SSL
           OpenSSL::Crypto)

target_compile_options(sigmax PUBLIC -g -O0)

add_executable(sigmax_app sigmax_app.cpp)
target_link_libraries(sigmax_app PRIVATE sigmax)

add_executable(tcp_app tcp_app.cpp)
target_link_libraries(tcp_app PRIVATE sigmax)





#include <mutex>
#include <thread> 
#include <chrono>
#include <format>
#include <noop_coro.h>
#include <sw/redis++/co_redis_cluster.h>

template<class Mutex>
struct MGuard{
    MGuard() = delete;
    MGuard( MGuard const& ) = delete;
    MGuard( MGuard&& ) = delete;
    MGuard& operator=( MGuard const& ) = delete;
    MGuard& operator=( MGuard&& ) = delete;

    MGuard( Mutex& m): m_(m) {
        std::cout << "MGuard c-tor " << this << " TryLOCK\n";
        m.lock();
        std::cout << "MGuard c-tor " << this << " LOCK\n";
    }
    ~MGuard( ) {
        m_.unlock();
        std::cout << "MGuard d-tor " << this << " UnLOCK\n";
    }
    private:
        Mutex& m_;
};

using co_redis_t = std::shared_ptr<sw::redis::CoRedisCluster>;
co_redis_t redis;

struct Some{
    Some( std::string const& s): str_(s) { std::cout << "    Some((string) c-tor  "<< this << ", string:<" << str_ << "> \n";}
    Some(){ std::cout << "    Some( c-tor "<< this << "\n";}
    Some( Some const& other ):str_( other.str_ )  { std::cout << "    Some( copy c-tor "<< this << "\n";}
    Some( Some& other ):str_( std::move( other.str_) )  { std::cout << "    Some( move c-tor "<< this << "\n";}
    ~Some( ) { std::cout << "    Some( move D-tor "<< this << "\n";}

    Some& operator=( Some const& other ) { 
        std::cout << "    Some( copy assigment op-tor "<< this << "\n";
        str_ = other.str_;
        return *this;
    }
    Some& operator=( Some& other ) { 
        std::cout << "    Some( move assigment op-tor "<< this << "\n";
        str_ = std::move( other.str_);
        return *this;
    }

    std::string_view str() {return str_;}
    private:
        std::string str_;

};

std::recursive_mutex mutex;

Task<std::string> third_nested_coroutine_function() {
    std::cout << std::this_thread::get_id() << "::" << "      Inside 3-nd nested_coroutine_function: starting async operation." << std::endl;

    auto time = std::chrono::system_clock::now();

    // auto coro = redis->set("curtime", std::format( "time:[{:%Y-%m-%d %X%Ez}]", time ) );
    // co_await coro;
    // MGuard g( mutex );
    co_await redis->set("curtime", std::format( "time:[{:%Y-%m-%d %X%Ez}]", time ) );

    std::cout << std::this_thread::get_id() << "::" << "      Inside  3-nd nested_coroutine_function: async operation finished." << std::endl;
    // auto coro2 = redis->get("curtime" );
    // auto sec = co_await coro2;
    auto sec = co_await redis->get("curtime" );
    co_return sec ? *sec : "nil";
}

Task<std::string> second_nested_coroutine_function() {
    // MGuard g( mutex );
    std::cout << std::this_thread::get_id() << "::" << "    Inside 2-nd nested_coroutine_function: starting async operation." << std::endl;
    auto sec = co_await third_nested_coroutine_function(); // Using co_await within the nested coroutine
    std::cout << std::this_thread::get_id() << "::" << "    Inside  2-nd nested_coroutine_function: async operation finished." << std::endl;
    co_return sec;
}

Task<Some> nested_coroutine_function() {
    std::cout << std::this_thread::get_id() << "::" << "  Inside nested_coroutine_function: starting async operation." << std::endl;
    auto sec = co_await second_nested_coroutine_function(); // Using co_await within the nested coroutine
    std::cout << std::this_thread::get_id() << "::" << "  Inside nested_coroutine_function: async operation finished." << std::endl;
    co_return Some { sec };
}

Task<void, std::suspend_never> main_coroutine_function() {
    std::cout << std::this_thread::get_id() << "::" << "Main coroutine: Calling nested coroutine." << std::endl;
    // auto sec = co_await nested_coroutine_function(); // co_awaiting the nested coroutine
    // std::cout << std::this_thread::get_id() << "::" << sec.str() << std::endl;
    std::cout << std::this_thread::get_id() << "::" << ( co_await second_nested_coroutine_function() ) << std::endl;
    std::cout << std::this_thread::get_id() << "::" << "Main coroutine: Nested coroutine completed." << std::endl;
    co_return;
}

Task<void, std::suspend_never> redis_coroutine_function() {
    std::cout << std::this_thread::get_id() << "::" << "Redis coroutine: Calling nested coroutine." << std::endl;
    co_await redis->set("curtime", "time:[{:%Y-%m-%d %X%Ez}]" );

    std::cout << std::this_thread::get_id() << "::" << "Redis coroutine: Nested coroutine completed." << std::endl;
    co_return;
}

Task<void, std::suspend_always> main_redis_coroutine_function() {
    std::cout << std::this_thread::get_id() << "::" << "MAIN Redis coroutine: Calling nested coroutine." << std::endl;
    co_await redis->set("curtime", "time:[{:%Y-%m-%d %X%Ez}]" );

    //
    redis_coroutine_function();

    std::cout << std::this_thread::get_id() << "::" << "MAIN Redis coroutine: Nested coroutine completed." << std::endl;
    co_return;
}

void custom_shared_ptr_deleter(){

    std::shared_ptr<Some> smart_pointer(  
        new Some("custom_shared_ptr_deleter"), 
        
        []( Some* ptr) -> Task<void, std::suspend_never> {
            const auto& data = std::string( ptr->str().data() ) + std::format( ", time:[{:%Y-%m-%d %X%Ez}]", std::chrono::system_clock::now() );

            try{

                auto ret = co_await redis ->set("custom_deleter", data,  std::chrono::milliseconds(10000) );
                std::cout << "custom_shared_ptr_deleter:: -- set value to redis, ret <" << ret << ">\n";

                auto val = co_await redis ->get("custom_deleter" );
                if ( val )
                    std::cout << "custom_shared_ptr_deleter:: -- get value from redis, val<" << val.value() << ">\n";
                else
                    std::cout << "custom_shared_ptr_deleter:: -- get value from redis, but NO key <custom_deleter> in Redis\n";

                throw std::logic_error( data );

            }
            catch (std::exception const& e){
                std::cout << "custom_shared_ptr_deleter:: -- catch exception, e.what<" << e.what() << ">\n";
            }
            delete ptr;
            co_return;
        }
    );


}


int main() {

    redis = std::make_shared<sw::redis::CoRedisCluster>( "tcp://default:pocpoc2024@10.84.44.230:3005" );
    std::this_thread::sleep_for(std::chrono::seconds(1));
    // Task<void> task = main_coroutine_function();
    // task();

    // main_redis_coroutine_function()();

    std::cout << "--------------------------------------\n";
    // Task<void> task = redis_coroutine_function();

    custom_shared_ptr_deleter();

    std::this_thread::sleep_for(std::chrono::seconds(3)); // Give time for threads to finish

    return 0;
}


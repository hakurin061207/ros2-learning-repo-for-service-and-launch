#include"rclcpp/rclcpp.hpp"
#include"chrono"
#include"geometry_msgs/msg/twist.hpp"
// #include"turtlesim/msg/pose.hpp"
#include"rcl_interfaces/msg/parameter.hpp"
#include"chapter4_service/srv/patrol.hpp"
#include"rcl_interfaces/msg/parameter_value.hpp"
#include"rcl_interfaces/msg/parameter_type.hpp"
#include"rcl_interfaces/srv/set_parameters.hpp"
#include"ctime"
/*//////////////这里是消息接口//////////////

通过终端命令，可以看到ros2官方定义的设置参数的srv文件，

hakurin@hakurin-VMware-Virtual-Platform:~/server_ros2_practise_ws$ ros2 interface show rcl_interfaces/srv/SetParameters
# A list of parameters to set.
Parameter[] parameters
	string name
	ParameterValue value
		uint8 type
		bool bool_value
		int64 integer_value
		float64 double_value
		string string_value
		byte[] byte_array_value
		bool[] bool_array_value
		int64[] integer_array_value
		float64[] double_array_value
		string[] string_array_value

---
# Indicates whether setting each parameter succeeded or not and why.
SetParametersResult[] results
	bool successful
	string reason
*/
using SetParam=rcl_interfaces::srv::SetParameters;
using Patrol = chapter4_service::srv::Patrol;
using namespace std::chrono_literals;

class PatrolClient:public rclcpp::Node
{
    private:
        rclcpp::TimerBase::SharedPtr timer;
        rclcpp::Client<Patrol>::SharedPtr patrol_client;
    public:

        PatrolClient(const std::string& name):Node(name)
        {
            srand(time(NULL));//创建随机数种子

            patrol_client=this->create_client<Patrol>("patrol");
            timer=this->create_wall_timer(10s,[&]() ->void{
                while (!this->patrol_client->wait_for_service(1s)){
                    if (!rclcpp::ok()){
                        RCLCPP_ERROR(this->get_logger(),"------rclcpp未启动-------");
                        return;
                    }
                    RCLCPP_INFO(this->get_logger(),"-----等待服务上线-----");
                }
                //构造请求的对象
                auto request =std::make_shared<Patrol::Request>();
                request->target_x=rand()%15;
                request->target_y=rand()%15;
                RCLCPP_INFO(this->get_logger(),"准备好目标点%f,%f",request->target_x,request->target_y);
                //发送请求
                this->patrol_client->async_send_request(request,[&](rclcpp::Client<Patrol>::SharedFuture result_future)->void{
                    auto response = result_future.get();
                    if(response->result==Patrol::Response::SUCCESS){
                        RCLCPP_INFO(get_logger(),"请求成功");
                    }
                    if(response->result==Patrol::Response::FAIL){
                        RCLCPP_INFO(get_logger(),"请求成功");     

                    }                    
                });

            });
        }
        /*创建客户端发送修改参数请求,
        什么意思？没懂，感觉和一般的创建客户端不一样，没有像rclcpp::Client<Patrol>::SharedPtr patrol_client;这样先声明----因为这个调用不需要长期储存，调用的时候就创建，在函数作用域结束后自动销毁
        而且说这里请求的部分是外部传入----为了在创建的函数中，可以传入不同的参数*/
        
        SetParam::Response::SharedPtr call_set_parameters(const rcl_interfaces::msg::Parameter& param)
        {
            auto param_client=this->create_client<SetParam>("/node_ctrl/set_parameters");
            while (!param_client->wait_for_service(1s)){
                if (!rclcpp::ok()){
                    RCLCPP_ERROR(this->get_logger(),"------rclcpp未启动-------");
                    return nullptr;
                }
                    RCLCPP_INFO(this->get_logger(),"-----等待参数服务上线-----");
            }
            //构造请求的对象
            auto request =std::make_shared<SetParam::Request>();
            request->parameters.push_back(param);//Request内含parameters这个数组
            //教程里说这里是同步发送请求，但这里难道不是和构造函数里写的异步发送请求是一个函数吗？----确实是一个，因为ros2里面没有同步发送请求的函数，只有异步，这里说同步只是通过future写了一个异步强行转换为同步
            auto future = param_client->async_send_request(request);//async_send_request这个函数是做什么的？----异步发送请求，返回shared_future类型的指针
            /*整个文件内没有真正实现参数修改，都是通过外部服务实现的*/
            rclcpp::spin_until_future_complete(this->get_node_base_interface(),future);//spin_until_future_complete这个函数又是做什么的？----通过future这个特殊共享指针
                                                                                      //将进程卡住，等待异步请求被回应,spin_until_future_complete内部可以认为是固定写法
            auto response=future.get();//获取服务传回来的参数并赋值给response来return
            return response;
                
        }
        /*更新参数lambda
        用于主函数内调用然后可以用来修改lambda的值*/
        void update_server_param_lambda(double lambda_)
        {
            /*param是想要传入lambda值所必需的接口文件格式，写在srv文件的“---”上面*/
            auto param =rcl_interfaces::msg::Parameter();//创建参数对像
            param.name="lambda_";//给参数创建的对象命名
            /*由于value又是消息接口，所以不能直接写*/
            auto param_value = rcl_interfaces::msg::ParameterValue();
            param_value.type = rcl_interfaces::msg::ParameterType::PARAMETER_DOUBLE;//这又是什么语法？----访问静态常量的语法
            param_value.double_value = lambda_;
            param.value = param_value;
            /*请求更新参数处理*/

            auto response = this->call_set_parameters(param);
            if (response==NULL){
                RCLCPP_INFO(this->get_logger(),"参数更新失败");
                return;
            }
            /*这里response又是什么？----srv文件的response接口定义，写在srv文件的“---”下面
            call_set_parameters是什么结构的----传入想要修改的参数*/
            for (auto result:response->results){
                if(result.successful==false){
                    RCLCPP_INFO(this->get_logger(),"参数更新失败，原因：%s",result.reason.c_str());
                }
                else{
                    RCLCPP_INFO(this->get_logger(),"参数更新成功");
                }
            }
        }
       /*最后调试也没看懂*/
};
int main(int argc,char** argv)
{
    rclcpp::init(argc,argv);
    auto node =std::make_shared<PatrolClient>("node_client");//实例化的时候用make_shared有利于节省开销
    node->update_server_param_lambda(4.0);
    rclcpp::spin(node);
    rclcpp::shutdown();
    return 0;
}
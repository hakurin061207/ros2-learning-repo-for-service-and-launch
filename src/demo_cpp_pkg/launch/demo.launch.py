import launch
import launch_ros

def generate_launch_description():#这个函数名是钉死的
    #声明一个launch参数
    action_declare_arg_background_g=launch.actions.DeclareLaunchArgument("launch_args_bg",default_value="150")
    #把launch参数手动传递给某个节点
    """产生launch描述"""
    action_node_turtlesim_node=launch_ros.actions.Node(
        package='turtlesim',
        executable='turtlesim_node',
        parameters=[{'background_g':launch.substitutions.LaunchConfiguration('launch_args_bg',default="150")}],
                                    #launch.substitutions.LaunchConfiguration用于将动作转换为参数从而传递给parameter
        output='screen'#输出到屏幕
    )
    action_node_patrol_client_node=launch_ros.actions.Node(
        package='demo_cpp_pkg',
        executable='patrol_client',
        output='log'#输出到日志
    )
    action_node_turtle_control_node=launch_ros.actions.Node(
        package='demo_cpp_pkg',
        executable='turtle_control',
        output='both'#同时输出到屏幕和日志
    )
 
    return launch.LaunchDescription([
        #actions动作
        action_declare_arg_background_g,
        action_node_turtlesim_node,
        action_node_patrol_client_node,
        action_node_turtle_control_node

    ])
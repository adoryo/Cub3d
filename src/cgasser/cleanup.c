/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   cleanup.c                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: atrombel <atrombel@student.42lausanne.c    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/02 10:37:35 by cgasser           #+#    #+#             */
/*   Updated: 2026/12/28 09:29:29 by atrombel         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "cgasser.h"

static void	destroy_texture(void *mlx_ptr, t_img *texture)
{
	if (texture->ptr)
	{
		mlx_destroy_image(mlx_ptr, texture->ptr);
		texture->ptr = NULL;
	}
}

void	destroy_textures(t_data *data)
{
	if (!data->display.mlx_ptr)
		return ;
	destroy_texture(data->display.mlx_ptr, &data->display.tex_north);
	destroy_texture(data->display.mlx_ptr, &data->display.tex_south);
	destroy_texture(data->display.mlx_ptr, &data->display.tex_west);
	destroy_texture(data->display.mlx_ptr, &data->display.tex_east);
}

int	ft_kill_mlx(t_data *data)
{
	if (data->display.mlx_ptr)
	{
		destroy_textures(data);
		if (data->display.frame.ptr)
		{
			mlx_destroy_image(data->display.mlx_ptr, data->display.frame.ptr);
			data->display.frame.ptr = NULL;
		}
		if (data->display.win_ptr)
		{
			mlx_destroy_window(data->display.mlx_ptr, data->display.win_ptr);
			data->display.win_ptr = NULL;
		}
		mlx_destroy_display(data->display.mlx_ptr);
		free(data->display.mlx_ptr);
		data->display.mlx_ptr = NULL;
	}
	return (0);
}
